/* FICHIER : src/animation.c */
/**
 * @file animation.c
 * @brief Mode interactif : dessin des structures et animation pas à pas.
 * @author Javerichalle MFINA
 */
#include "animation.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL/SDL.h>
#include <SDL/SDL_gfxPrimitives.h>

#define LARGEUR 900
#define HAUTEUR 600
#define MOT_MAX 32
#define NB_STRUCTURES_MAX 16
#define ZONE_X 70
#define ZONE_Y 130
#define ZONE_LARGEUR 810
#define PAS_MAX 100
#define BOITE_HAUTEUR 22
#define PAS_LIGNE 30
#define LIGNES_MAX 14
#define COLONNES_LISTE 8
#define PAUSE_MS 500

static const char * NOMS_OPERATIONS[3] = {"ajout", "recherche", "suppression"};
static const char * NOMS_ETAPES[5] = {"visite", "trouve", "insertion", "suppression", "rotation"};
/* Une couleur par étape, dans l'ordre de TypeEtape : visite, trouvé, insertion, suppression, rotation */
static const Uint8 COULEURS_ETAPES[5][3] = {
  {240, 190, 40},
  {15, 138, 95},
  {29, 95, 191},
  {200, 40, 40},
  {154, 59, 139}
};

/* Un mot rangé dans la structure, à la place donnée par parcourir */
typedef struct Boite Boite;
struct Boite {
  char mot[MOT_MAX];
  int ligne;
  int colonne;
};

/* La photo de la structure à un instant donné */
typedef struct Image Image;
struct Image {
  Boite * tab;
  int nb;
  int capacite;
};

/* Une étape signalée par la structure pendant une opération */
typedef struct Etape Etape;
struct Etape {
  TypeEtape type;
  char mot[MOT_MAX];
};

/* Les étapes d'une opération, dans l'ordre */
typedef struct Etapes Etapes;
struct Etapes {
  Etape * tab;
  int nb;
  int capacite;
};

/* Tout ce que la fenêtre affiche */
typedef struct Session Session;
struct Session {
  Plugin * plugins;
  void * structures[NB_STRUCTURES_MAX];
  int nb;
  int choix;
  char saisie[MOT_MAX];
  int longueur;
  char message[256];
  long derniere;
  Image avant;
  Image apres;
  Etapes etapes;
};

/* Agrandit le tableau de boîtes s'il est plein */
/* Renvoie 1 si réussi, 0 si la mémoire manque */
/* Complexité : O(n) */
static int Image_update(Image * image) {
  Boite * tmp = NULL;
  int capacite = image->nb * 2 + 10;
  if((tmp = (Boite *)realloc(image->tab, capacite * sizeof(Boite))) == NULL) {
    fprintf(stderr, "Image_update : erreur d'allocation\n");
    return 0;
  }
  image->tab = tmp;
  image->capacite = capacite;
  return 1;
}

/* Appelée par parcourir pour chaque mot : le range dans l'image */
/* Complexité : O(1) en moyenne */
static void Image_visiter(const char * mot, int ligne, int colonne, void * contexte) {
  Image * image = (Image *)contexte;
  Boite * boite = NULL;
  if(image->nb == image->capacite && !Image_update(image)) {
    return;
  }
  boite = image->tab + image->nb;
  snprintf(boite->mot, MOT_MAX, "%s", mot);
  boite->ligne = ligne;
  boite->colonne = colonne;
  ++(image->nb);
}

/* Prend la photo de la structure (les mots et leur place) */
/* Complexité : O(n) */
static void Image_prendre(Image * image, const Structure * fiche, void * structure) {
  image->nb = 0;
  fiche->parcourir(structure, Image_visiter, image);
}

/* Agrandit le tableau d'étapes s'il est plein */
/* Renvoie 1 si réussi, 0 si la mémoire manque */
/* Complexité : O(n) */
static int Etapes_update(Etapes * etapes) {
  Etape * tmp = NULL;
  int capacite = etapes->nb * 2 + 10;
  if((tmp = (Etape *)realloc(etapes->tab, capacite * sizeof(Etape))) == NULL) {
    fprintf(stderr, "Etapes_update : erreur d'allocation\n");
    return 0;
  }
  etapes->tab = tmp;
  etapes->capacite = capacite;
  return 1;
}

/* Appelée par la structure (observer) à chaque étape : on la note */
/* Les étapes sont montrées après l'opération, quand la structure est stable */
/* Complexité : O(1) en moyenne */
static void Etapes_noter(TypeEtape type, const char * mot, void * contexte) {
  Etapes * etapes = (Etapes *)contexte;
  Etape * etape = NULL;
  if(etapes->nb == etapes->capacite && !Etapes_update(etapes)) {
    return;
  }
  etape = etapes->tab + etapes->nb;
  etape->type = type;
  snprintf(etape->mot, MOT_MAX, "%s", mot);
  ++(etapes->nb);
}

/* Nombre de lignes différentes plus petites que ligne : rang d'affichage */
/* Les lignes vides (cases vides de la table) ne prennent pas de place */
/* Complexité : O(n²) */
static int Image_rangee(const Image * image, int ligne) {
  int i, j, deja, res = 0;
  for(i = 0; i < image->nb; ++i) {
    if(image->tab[i].ligne >= ligne) {
      continue;
    }
    deja = 0;
    for(j = 0; j < i && !deja; ++j) {
      deja = (image->tab[j].ligne == image->tab[i].ligne);
    }
    if(!deja) {
      ++res;
    }
  }
  return res;
}

/* Indique si tous les mots sont sur la même ligne (cas de la liste) */
/* Complexité : O(n) */
static int Image_une_ligne(const Image * image) {
  int i;
  for(i = 1; i < image->nb; ++i) {
    if(image->tab[i].ligne != image->tab[0].ligne) {
      return 0;
    }
  }
  return 1;
}

/* Calcule la place à l'écran de chaque boîte : rangée et colonne */
/* Une seule ligne : on revient à la ligne tous les COLONNES_LISTE mots */
/* Renvoie la largeur d'une colonne en pixels */
/* Complexité : O(n²) */
static int Image_placer(const Image * image, int rangees[], int colonnes[]) {
  int i, nb_colonnes = 1;
  int une_ligne = Image_une_ligne(image);
  for(i = 0; i < image->nb; ++i) {
    if(une_ligne) {
      rangees[i] = image->tab[i].colonne / COLONNES_LISTE;
      colonnes[i] = image->tab[i].colonne % COLONNES_LISTE;
    } else {
      rangees[i] = Image_rangee(image, image->tab[i].ligne);
      colonnes[i] = image->tab[i].colonne;
    }
    if(colonnes[i] + 1 > nb_colonnes) {
      nb_colonnes = colonnes[i] + 1;
    }
  }
  return (ZONE_LARGEUR / nb_colonnes < PAS_MAX) ? ZONE_LARGEUR / nb_colonnes : PAS_MAX;
}

/* Dessine un texte coupé pour tenir dans la largeur donnée (8 pixels par lettre) */
/* Complexité : O(longueur du texte) */
static void dessiner_texte(SDL_Surface * ecran, int x, int y, const char * texte, int largeur, Uint8 r, Uint8 g, Uint8 b) {
  char court[MOT_MAX];
  int i, nb_lettres = largeur / 8;
  for(i = 0; i < nb_lettres && i < MOT_MAX - 1 && texte[i] != '\0'; ++i) {
    court[i] = texte[i];
  }
  court[i] = '\0';
  stringRGBA(ecran, (Sint16)x, (Sint16)y, court, r, g, b, 255);
}

/* Dessine les mots de la structure ; le mot de l'étape est coloré */
/* Le numéro à gauche est la ligne donnée par parcourir (case de la table, profondeur dans l'AVL) */
/* Complexité : O(n²) */
static void Image_dessiner(SDL_Surface * ecran, const Image * image, const Etape * etape) {
  int * rangees = NULL;
  int * colonnes = NULL;
  int i, j, x, y, pas, largeur, une_ligne, cache = 0;
  const Uint8 * couleur = NULL;
  char numero[24];
  if(image->nb == 0) {
    stringRGBA(ecran, ZONE_X, ZONE_Y, "(structure vide)", 120, 120, 120, 255);
    return;
  }
  if((rangees = (int *)malloc(2 * image->nb * sizeof(int))) == NULL) {
    fprintf(stderr, "Image_dessiner : erreur d'allocation\n");
    return;
  }
  colonnes = rangees + image->nb;
  une_ligne = Image_une_ligne(image);
  pas = Image_placer(image, rangees, colonnes);
  largeur = pas - 8;
  for(i = 0; i < image->nb; ++i) {
    if(rangees[i] >= LIGNES_MAX) {
      ++cache;
      continue;
    }
    x = ZONE_X + colonnes[i] * pas;
    y = ZONE_Y + rangees[i] * PAS_LIGNE;
    if(!une_ligne) {
      snprintf(numero, sizeof(numero), "%d", image->tab[i].ligne);
      stringRGBA(ecran, 15, (Sint16)(y + 7), numero, 120, 120, 120, 255);
    }
    for(j = 0; j < image->nb; ++j) {
      if(image->tab[j].ligne == image->tab[i].ligne && image->tab[j].colonne == image->tab[i].colonne + 1 && rangees[j] == rangees[i]) {
        lineRGBA(ecran, (Sint16)(x + largeur), (Sint16)(y + BOITE_HAUTEUR / 2), (Sint16)(x + pas), (Sint16)(y + BOITE_HAUTEUR / 2), 120, 120, 120, 255);
      }
    }
    couleur = NULL;
    if(etape != NULL && strcmp(etape->mot, image->tab[i].mot) == 0) {
      couleur = COULEURS_ETAPES[etape->type];
    }
    if(couleur != NULL) {
      boxRGBA(ecran, (Sint16)x, (Sint16)y, (Sint16)(x + largeur), (Sint16)(y + BOITE_HAUTEUR), couleur[0], couleur[1], couleur[2], 255);
      dessiner_texte(ecran, x + 4, y + 7, image->tab[i].mot, largeur - 6, 255, 255, 255);
    } else {
      boxRGBA(ecran, (Sint16)x, (Sint16)y, (Sint16)(x + largeur), (Sint16)(y + BOITE_HAUTEUR), 255, 255, 255, 255);
      dessiner_texte(ecran, x + 4, y + 7, image->tab[i].mot, largeur - 6, 30, 30, 30);
    }
    rectangleRGBA(ecran, (Sint16)x, (Sint16)y, (Sint16)(x + largeur), (Sint16)(y + BOITE_HAUTEUR), 90, 90, 90, 255);
  }
  if(cache > 0) {
    snprintf(numero, sizeof(numero), "+%d mots", cache);
    stringRGBA(ecran, ZONE_X, (Sint16)(ZONE_Y + LIGNES_MAX * PAS_LIGNE), numero, 120, 120, 120, 255);
  }
  free(rangees);
}

/* Dessine toute la fenêtre : structures, mot tapé, dessin, message, aide */
/* Complexité : O(n²) */
static void Session_dessiner(SDL_Surface * ecran, const Session * session, const Image * image, const Etape * etape) {
  const Structure * fiche = session->plugins[session->choix].fiche;
  char ligne[160];
  int i, x = 15;
  SDL_FillRect(ecran, NULL, SDL_MapRGB(ecran->format, 248, 248, 252));
  for(i = 0; i < session->nb; ++i) {
    if(i == session->choix) {
      boxRGBA(ecran, (Sint16)(x - 4), 10, (Sint16)(x + 8 * (int)strlen(session->plugins[i].fiche->nom) + 4), 26, 29, 95, 191, 255);
      stringRGBA(ecran, (Sint16)x, 14, session->plugins[i].fiche->nom, 255, 255, 255, 255);
    } else {
      stringRGBA(ecran, (Sint16)x, 14, session->plugins[i].fiche->nom, 90, 90, 90, 255);
    }
    x += 8 * (int)strlen(session->plugins[i].fiche->nom) + 24;
  }
  snprintf(ligne, sizeof(ligne), "%d mot(s)   comparaisons : %ld au total, %ld pour la derniere operation",
           image->nb, fiche->operations(session->structures[session->choix]), session->derniere);
  stringRGBA(ecran, 15, 40, ligne, 30, 30, 30, 255);
  snprintf(ligne, sizeof(ligne), "Mot : %s_", session->saisie);
  stringRGBA(ecran, 15, 66, ligne, 30, 30, 30, 255);
  stringRGBA(ecran, 15, 92, session->message, 29, 95, 191, 255);
  Image_dessiner(ecran, image, etape);
  x = 15;
  for(i = 0; i < 5; ++i) {
    boxRGBA(ecran, (Sint16)x, 552, (Sint16)(x + 10), 562, COULEURS_ETAPES[i][0], COULEURS_ETAPES[i][1], COULEURS_ETAPES[i][2], 255);
    stringRGBA(ecran, (Sint16)(x + 16), 554, NOMS_ETAPES[i], 60, 60, 60, 255);
    x += 16 + 8 * (int)strlen(NOMS_ETAPES[i]) + 24;
  }
  stringRGBA(ecran, 15, 578, "lettres : taper   1 ajouter   2 chercher   3 supprimer   Tab structure   Echap quitter", 60, 60, 60, 255);
  SDL_Flip(ecran);
}

/* Fait l'opération sur le mot tapé, puis rejoue ses étapes une par une */
/* Visite, trouvé, suppression : dessinés sur la structure d'avant ; insertion, rotation : d'après */
/* Complexité : celle de l'opération + O(e × n²) pour le dessin des e étapes */
static void Session_operation(SDL_Surface * ecran, Session * session, int operation) {
  const Structure * fiche = session->plugins[session->choix].fiche;
  void * structure = session->structures[session->choix];
  const Image * image = NULL;
  Etape * etape = NULL;
  long avant = fiche->operations(structure);
  Resultat res = RES_ERREUR;
  int i;
  if(session->longueur == 0) {
    snprintf(session->message, sizeof(session->message), "Tapez d'abord un mot.");
    return;
  }
  Image_prendre(&(session->avant), fiche, structure);
  session->etapes.nb = 0;
  if(operation == 0) {
    res = fiche->ajouter(structure, session->saisie);
  } else if(operation == 1) {
    res = fiche->chercher(structure, session->saisie);
  } else {
    res = fiche->supprimer(structure, session->saisie);
  }
  Image_prendre(&(session->apres), fiche, structure);
  session->derniere = fiche->operations(structure) - avant;
  for(i = 0; i < session->etapes.nb; ++i) {
    etape = session->etapes.tab + i;
    image = (etape->type == ETAPE_INSERTION || etape->type == ETAPE_ROTATION) ? &(session->apres) : &(session->avant);
    snprintf(session->message, sizeof(session->message), "%s de \"%s\" - etape %d/%d : %s \"%s\"",
             NOMS_OPERATIONS[operation], session->saisie, i + 1, session->etapes.nb, NOMS_ETAPES[etape->type], etape->mot);
    Session_dessiner(ecran, session, image, etape);
    SDL_Delay(PAUSE_MS);
  }
  if(res == RES_OK) {
    snprintf(session->message, sizeof(session->message), "%s de \"%s\" : fait en %ld comparaison(s).", NOMS_OPERATIONS[operation], session->saisie, session->derniere);
  } else if(res == RES_ABSENT) {
    snprintf(session->message, sizeof(session->message), "%s de \"%s\" : %s (%ld comparaison(s)).", NOMS_OPERATIONS[operation], session->saisie,
             operation == 0 ? "deja present" : "absent", session->derniere);
  } else {
    snprintf(session->message, sizeof(session->message), "%s de \"%s\" : erreur (memoire).", NOMS_OPERATIONS[operation], session->saisie);
  }
  printf("%s : %s\n", fiche->nom, session->message);
  session->saisie[0] = '\0';
  session->longueur = 0;
}

/* Traite une touche ; renvoie 1 pour quitter */
/* Seulement des lettres sans accent et le tiret : la police de SDL_gfx n'a pas les accents */
/* Complexité : celle de l'opération demandée */
static int Session_touche(SDL_Surface * ecran, Session * session, const SDL_keysym * touche) {
  Uint16 lettre = touche->unicode;
  switch(touche->sym) {
    case SDLK_ESCAPE:
      return 1;
    case SDLK_TAB:
      session->choix = (session->choix + 1) % session->nb;
      session->derniere = 0;
      session->message[0] = '\0';
      return 0;
    case SDLK_BACKSPACE:
      if(session->longueur > 0) {
        --(session->longueur);
        session->saisie[session->longueur] = '\0';
      }
      return 0;
    case SDLK_1: case SDLK_KP1:
      Session_operation(ecran, session, 0);
      return 0;
    case SDLK_2: case SDLK_KP2:
      Session_operation(ecran, session, 1);
      return 0;
    case SDLK_3: case SDLK_KP3:
      Session_operation(ecran, session, 2);
      return 0;
    default:
      break;
  }
  if(((lettre >= 'a' && lettre <= 'z') || (lettre >= 'A' && lettre <= 'Z') || lettre == '-') && session->longueur < MOT_MAX - 1) {
    session->saisie[session->longueur] = (char)lettre;
    ++(session->longueur);
    session->saisie[session->longueur] = '\0';
  }
  return 0;
}

/* Crée une structure vide par plugin et branche l'observateur */
/* Renvoie 1 si réussi, 0 sinon */
/* Complexité : O(nb) */
static int Session_creer(Session * session, Plugin plugins[], int nb_plugins) {
  int i;
  memset(session, 0, sizeof(Session));
  session->plugins = plugins;
  session->nb = (nb_plugins < NB_STRUCTURES_MAX) ? nb_plugins : NB_STRUCTURES_MAX;
  for(i = 0; i < session->nb; ++i) {
    if((session->structures[i] = plugins[i].fiche->creer()) == NULL) {
      fprintf(stderr, "Session_creer : impossible de creer %s\n", plugins[i].fiche->nom);
      return 0;
    }
    plugins[i].fiche->observer(session->structures[i], Etapes_noter, &(session->etapes));
  }
  snprintf(session->message, sizeof(session->message), "Tapez un mot, puis 1, 2 ou 3.");
  return 1;
}

/* Détruit les structures et libère les tableaux de la session */
/* Complexité : O(n) */
static void Session_free(Session * session) {
  int i;
  for(i = 0; i < session->nb; ++i) {
    if(session->structures[i] != NULL) {
      session->plugins[i].fiche->detruire(session->structures[i]);
      session->structures[i] = NULL;
    }
  }
  free(session->avant.tab);
  free(session->apres.tab);
  free(session->etapes.tab);
  session->avant.tab = NULL;
  session->apres.tab = NULL;
  session->etapes.tab = NULL;
}

/* Ouvre la fenêtre et répond aux touches jusqu'à Échap, puis libère tout (cache de SDL_gfx compris) */
/* Complexité : celle des opérations demandées */
int Animation_interactif(Plugin plugins[], int nb_plugins) {
  SDL_Surface * ecran = NULL;
  SDL_Event event;
  Session session;
  int fin = 0;
  if(nb_plugins <= 0) {
    fprintf(stderr, "Animation_interactif : aucun plugin\n");
    return 0;
  }
  if(!Session_creer(&session, plugins, nb_plugins)) {
    Session_free(&session);
    return 0;
  }
  if(SDL_Init(SDL_INIT_VIDEO) != 0) {
    fprintf(stderr, "Animation_interactif : %s\n", SDL_GetError());
    Session_free(&session);
    return 0;
  }
  if((ecran = SDL_SetVideoMode(LARGEUR, HAUTEUR, 32, SDL_HWSURFACE | SDL_DOUBLEBUF)) == NULL) {
    fprintf(stderr, "Animation_interactif : %s\n", SDL_GetError());
    SDL_Quit();
    Session_free(&session);
    return 0;
  }
  SDL_WM_SetCaption("Comparateur - mode interactif", NULL);
  SDL_EnableUNICODE(1);
  Image_prendre(&(session.apres), plugins[0].fiche, session.structures[0]);
  Session_dessiner(ecran, &session, &(session.apres), NULL);
  while(!fin && SDL_WaitEvent(&event)) {
    if(event.type == SDL_QUIT) {
      fin = 1;
    } else if(event.type == SDL_KEYDOWN) {
      fin = Session_touche(ecran, &session, &(event.key.keysym));
    }
    if(!fin) {
      Image_prendre(&(session.apres), plugins[session.choix].fiche, session.structures[session.choix]);
      Session_dessiner(ecran, &session, &(session.apres), NULL);
    }
  }
  gfxPrimitivesSetFont(NULL, 0, 0);
  SDL_Quit();
  Session_free(&session);
  return 1;
}
