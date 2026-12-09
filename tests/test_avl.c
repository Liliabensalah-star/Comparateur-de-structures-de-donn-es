/* +----------------------------+ */
/* | FICHIER : tests/test_avl.c | */
/* +----------------------------+ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include "structure.h"

static int nb_erreurs = 0;

/* Affiche OK si la condition est vraie, ECHEC sinon */
static void verifier(int condition, const char * message) {
  if(condition) {
    printf("OK    : %s\n", message);
  } else {
    printf("ECHEC : %s\n", message);
    ++nb_erreurs;
  }
}

/* Ce que parcourir doit donner : ordre alphabétique, profondeur, rang */
static const char * attendu_mot[] = {"abri", "chat", "lion"};
static const int attendu_ligne[] = {1, 0, 1};
static int nb_visites = 0;
static int parcours_ok = 1;

/* Affiche un mot et sa place, et vérifie qu'elle est la bonne */
static void verifier_mot(const char * mot, int ligne, int colonne, void * contexte) {
  (void)contexte;
  printf("  [ligne %d, colonne %d] %s\n", ligne, colonne, mot);
  if(nb_visites >= 3 || colonne != nb_visites
     || strcmp(mot, attendu_mot[nb_visites]) != 0
     || ligne != attendu_ligne[nb_visites]) {
    parcours_ok = 0;
  }
  ++nb_visites;
}

/* Compte les étapes envoyées à l'animation */
static void compter_etape(TypeEtape type, const char * mot, void * contexte) {
  (void)type;
  (void)mot;
  ++(*(int *)contexte);
}

/* Retient la profondeur maximale vue (donnée à parcourir) */
static void profondeur_max(const char * mot, int ligne, int colonne, void * contexte) {
  int * max = (int *)contexte;
  (void)mot;
  (void)colonne;
  if(ligne > *max) {
    *max = ligne;
  }
}

/* Compte seulement les rotations signalées à l'animation */
static void compter_rotation(TypeEtape type, const char * mot, void * contexte) {
  (void)mot;
  if(type == ETAPE_ROTATION) {
    ++(*(int *)contexte);
  }
}

/* Tâche H : les rotations gardent l'arbre équilibré */
static void test_rotations(const Structure * st) {
  void * arbre = NULL;
  char mot[32];
  int i;
  int nb_rotations = 0;
  int prof = 0;
  int trouves = 0;

  /* a, b, c dans l'ordre : sans rotation ce serait une ligne de profondeur 2 */
  arbre = st->creer();
  st->observer(arbre, compter_rotation, &nb_rotations);
  st->ajouter(arbre, "a");
  st->ajouter(arbre, "b");
  st->ajouter(arbre, "c");
  st->observer(arbre, NULL, NULL);
  st->parcourir(arbre, profondeur_max, &prof);
  verifier(nb_rotations == 1 && prof == 1, "a, b, c : 1 rotation simple, b devient la racine");
  st->detruire(arbre);

  /* c, a, b : cas gauche-droite, il faut une double rotation */
  nb_rotations = 0;
  prof = 0;
  arbre = st->creer();
  st->observer(arbre, compter_rotation, &nb_rotations);
  st->ajouter(arbre, "c");
  st->ajouter(arbre, "a");
  st->ajouter(arbre, "b");
  st->observer(arbre, NULL, NULL);
  st->parcourir(arbre, profondeur_max, &prof);
  verifier(nb_rotations == 2 && prof == 1, "c, a, b : double rotation, b devient la racine");
  st->detruire(arbre);

  /* 10000 mots déjà triés : le pire cas sans rotation (profondeur 9999) */
  prof = 0;
  arbre = st->creer();
  for(i = 0; i < 10000; ++i) {
    sprintf(mot, "mot%05d", i);
    st->ajouter(arbre, mot);
  }
  for(i = 0; i < 10000; ++i) {
    sprintf(mot, "mot%05d", i);
    if(st->chercher(arbre, mot) == RES_OK) {
      ++trouves;
    }
  }
  st->parcourir(arbre, profondeur_max, &prof);
  printf("  10000 mots tries : profondeur maximale %d\n", prof);
  verifier(trouves == 10000, "10000 mots tries tous retrouves");
  verifier(prof <= 14, "10000 mots tries : arbre equilibre (profondeur <= 14)");
  st->detruire(arbre);
}

/* Vérifie l'ordre alphabétique et retient la profondeur maximale */
typedef struct Controle Controle;
struct Controle {
  const char * precedent;   /* mot vu juste avant (il reste dans l'arbre pendant le parcours) */
  int nb;
  int ordre_ok;
  int prof;
};

static void controler(const char * mot, int ligne, int colonne, void * contexte) {
  Controle * c = (Controle *)contexte;
  if(colonne != c->nb || (c->precedent != NULL && strcmp(c->precedent, mot) >= 0)) {
    c->ordre_ok = 0;
  }
  if(ligne > c->prof) {
    c->prof = ligne;
  }
  c->precedent = mot;
  ++(c->nb);
}

/* Parcourt l'arbre et remplit le contrôle */
static Controle controler_arbre(const Structure * st, void * arbre) {
  Controle c;
  c.precedent = NULL;
  c.nb = 0;
  c.ordre_ok = 1;
  c.prof = 0;
  st->parcourir(arbre, controler, &c);
  return c;
}

/* Compte seulement les suppressions signalées à l'animation */
static void compter_suppression(TypeEtape type, const char * mot, void * contexte) {
  (void)mot;
  if(type == ETAPE_SUPPRESSION) {
    ++(*(int *)contexte);
  }
}

/* Tâche O : suppression, l'arbre reste trié et équilibré */
static void test_suppression(const Structure * st) {
  const char * mots[] = {"lion", "chat", "ours", "abri", "fouine", "renard", "zebre"};
  void * arbre = NULL;
  Controle c;
  char mot[32];
  int i;
  int nb_suppressions = 0;
  int ok = 1;
  long avant = 0;

  /*        lion
   *       /    \
   *    chat     ours
   *    /  \     /  \
   * abri fouine renard zebre      */
  arbre = st->creer();
  for(i = 0; i < 7; ++i) {
    st->ajouter(arbre, mots[i]);
  }
  verifier(st->supprimer(arbre, "abri") == RES_OK, "suppression d'une feuille (abri)");
  verifier(st->supprimer(arbre, "chat") == RES_OK, "suppression d'un noeud a 1 enfant (chat)");
  verifier(st->supprimer(arbre, "ours") == RES_OK, "suppression d'un noeud a 2 enfants (ours)");
  verifier(st->supprimer(arbre, "lion") == RES_OK, "suppression de la racine (lion)");
  verifier(st->chercher(arbre, "lion") == RES_ABSENT && st->chercher(arbre, "renard") == RES_OK, "lion n'est plus la, renard est toujours la");
  verifier(st->supprimer(arbre, "lion") == RES_ABSENT, "supprimer deux fois le meme mot : RES_ABSENT");
  verifier(st->supprimer(arbre, "inconnu") == RES_ABSENT, "supprimer un mot absent : RES_ABSENT");
  verifier(st->taille(arbre) == 3, "il reste 3 mots");
  c = controler_arbre(st, arbre);
  verifier(c.ordre_ok && c.nb == 3, "les mots restants sont toujours dans l'ordre alphabetique");

  /* La suppression compte ses comparaisons et prévient l'animation */
  st->observer(arbre, compter_suppression, &nb_suppressions);
  avant = st->operations(arbre);
  st->supprimer(arbre, "zebre");
  st->observer(arbre, NULL, NULL);
  verifier(st->operations(arbre) > avant, "la suppression compte ses comparaisons");
  verifier(nb_suppressions == 1, "ETAPE_SUPPRESSION signalee une fois");
  st->detruire(arbre);

  /* 10000 mots tries : on en retire 1 sur 2, l'arbre doit rester equilibre */
  arbre = st->creer();
  for(i = 0; i < 10000; ++i) {
    sprintf(mot, "mot%05d", i);
    st->ajouter(arbre, mot);
  }
  for(i = 0; i < 10000; i += 2) {
    sprintf(mot, "mot%05d", i);
    if(st->supprimer(arbre, mot) != RES_OK) {
      ok = 0;
    }
  }
  for(i = 0; i < 10000; ++i) {
    sprintf(mot, "mot%05d", i);
    if(st->chercher(arbre, mot) != ((i % 2 == 0) ? RES_ABSENT : RES_OK)) {
      ok = 0;
    }
  }
  c = controler_arbre(st, arbre);
  printf("  5000 mots restants : profondeur maximale %d\n", c.prof);
  verifier(ok && st->taille(arbre) == 5000, "5000 suppressions, les bons mots restent");
  verifier(c.ordre_ok && c.prof <= 13, "apres 5000 suppressions : trie et equilibre (profondeur <= 13)");

  /* On vide tout l'arbre */
  for(i = 1; i < 10000; i += 2) {
    sprintf(mot, "mot%05d", i);
    st->supprimer(arbre, mot);
  }
  verifier(st->taille(arbre) == 0, "arbre vide apres avoir tout supprime");
  st->detruire(arbre);
}

int main() {
  const char * lib_path = "./plugins/avl.so";
  void * dlptr = NULL;
  const Structure * (*plugin)(void) = NULL;
  const Structure * st = NULL;
  void * arbre = NULL;
  int nb_etapes = 0;

  if((dlptr = dlopen(lib_path, RTLD_NOW)) == NULL) {
    fprintf(stderr, "Erreur d'ouverture du plugin \"%s\"\n%s\n", lib_path, dlerror());
    exit(EXIT_FAILURE);
  }
  if((plugin = (const Structure * (*)(void))dlsym(dlptr, "structure_plugin")) == NULL) {
    fprintf(stderr, "Erreur de lecture de \"structure_plugin\"\n%s\n", dlerror());
    dlclose(dlptr);
    exit(EXIT_FAILURE);
  }
  st = plugin();
  printf("Plugin charge : %s\n", st->nom);

  if((arbre = st->creer()) == NULL) {
    fprintf(stderr, "Erreur : creation de l'arbre impossible\n");
    dlclose(dlptr);
    exit(EXIT_FAILURE);
  }

  verifier(st->taille(arbre) == 0, "arbre vide au depart");
  verifier(st->chercher(arbre, "chat") == RES_ABSENT, "recherche dans un arbre vide");
  verifier(st->ajouter(arbre, "chat") == RES_OK, "ajout de chat (racine)");
  verifier(st->ajouter(arbre, "abri") == RES_OK, "ajout de abri (a gauche)");
  verifier(st->ajouter(arbre, "lion") == RES_OK, "ajout de lion (a droite)");
  verifier(st->ajouter(arbre, "chat") == RES_ABSENT, "doublon chat refuse");
  verifier(st->taille(arbre) == 3, "3 mots dans l'arbre");
  verifier(st->chercher(arbre, "abri") == RES_OK, "abri trouve");
  verifier(st->chercher(arbre, "ours") == RES_ABSENT, "ours absent");
  /* 0 + 1 + 1 + 1 (doublon) + 2 (abri) + 2 (ours) = 7 */
  verifier(st->operations(arbre) == 7, "7 comparaisons au total");

  st->observer(arbre, compter_etape, &nb_etapes);
  st->chercher(arbre, "lion");
  st->observer(arbre, NULL, NULL);
  /* visite chat, visite lion, trouve lion */
  verifier(nb_etapes == 3, "3 etapes signalees pour chercher lion");

  printf("Contenu de l'arbre :\n");
  st->parcourir(arbre, verifier_mot, NULL);
  verifier(parcours_ok && nb_visites == 3, "parcours : ordre alphabetique, profondeur et rang justes");

  st->detruire(arbre);
  arbre = NULL;

  test_rotations(st);
  test_suppression(st);

  dlclose(dlptr);
  dlptr = NULL;

  printf("Bilan : %d erreur(s)\n", nb_erreurs);
  exit(nb_erreurs == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
}