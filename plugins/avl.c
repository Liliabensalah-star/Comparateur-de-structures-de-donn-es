#include "structure.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Noeud Noeud;
struct Noeud {
  char * mot;
  int hauteur;
  Noeud * gauche;
  Noeud * droite;
};

typedef struct Arbre Arbre;
struct Arbre {
  Noeud * racine;
  size_t nb_mots;
  long nb_comparaisons;
  ObservateurEtape observateur;
  void * contexte;
};

static void * Arbre_creer(void) {
  Arbre * res = NULL;
  if((res = (Arbre *)malloc(sizeof(Arbre))) == NULL) {
    fprintf(stderr, "Arbre_creer : erreur d'allocation\n");
    return NULL;
  }
  res->racine = NULL;
  res->nb_mots = 0;
  res->nb_comparaisons = 0;
  res->observateur = NULL;
  res->contexte = NULL;
  return res;
}

static void Arbre_signaler(Arbre * arbre, TypeEtape type, const char * mot) {
  if(arbre->observateur != NULL) {
    arbre->observateur(type, mot, arbre->contexte);
  }
}

static int Arbre_comparer(Arbre * arbre, const char * mot, Noeud * noeud) {
  ++(arbre->nb_comparaisons);
  Arbre_signaler(arbre, ETAPE_VISITE, noeud->mot);
  return strcmp(mot, noeud->mot);
}

static Noeud * Noeud_alloc(const char * mot) {
  Noeud * res = NULL;
  if((res = (Noeud *)malloc(sizeof(Noeud))) == NULL) {
    fprintf(stderr, "Noeud_alloc : erreur d'allocation\n");
    return NULL;
  }
  if((res->mot = (char *)malloc((strlen(mot) + 1) * sizeof(char))) == NULL) {
    fprintf(stderr, "Noeud_alloc : erreur d'allocation du mot\n");
    free(res);
    return NULL;
  }
  strcpy(res->mot, mot);
  res->hauteur = 1;
  res->gauche = NULL;
  res->droite = NULL;
  return res;
}

static int Noeud_hauteur(const Noeud * noeud) {
  return (noeud == NULL) ? 0 : noeud->hauteur;
}

static void Noeud_maj_hauteur(Noeud * noeud) {
  int hg = Noeud_hauteur(noeud->gauche);
  int hd = Noeud_hauteur(noeud->droite);
  noeud->hauteur = 1 + (hg > hd ? hg : hd);
}

static int Noeud_equilibre(const Noeud * noeud) {
  return Noeud_hauteur(noeud->gauche) - Noeud_hauteur(noeud->droite);
}

static Noeud * Noeud_rotation_droite(Arbre * arbre, Noeud * y) {
  Noeud * x = y->gauche;
  y->gauche = x->droite;
  x->droite = y;
  Noeud_maj_hauteur(y);
  Noeud_maj_hauteur(x);
  Arbre_signaler(arbre, ETAPE_ROTATION, y->mot);
  return x;
}

static Noeud * Noeud_rotation_gauche(Arbre * arbre, Noeud * x) {
  Noeud * y = x->droite;
  x->droite = y->gauche;
  y->gauche = x;
  Noeud_maj_hauteur(x);
  Noeud_maj_hauteur(y);
  Arbre_signaler(arbre, ETAPE_ROTATION, x->mot);
  return y;
}

static Noeud * Noeud_equilibrer(Arbre * arbre, Noeud * noeud) {
  int eq = Noeud_equilibre(noeud);
  if(eq > 1) {
    if(Noeud_equilibre(noeud->gauche) < 0) {
      noeud->gauche = Noeud_rotation_gauche(arbre, noeud->gauche);
    }
    return Noeud_rotation_droite(arbre, noeud);
  }
  if(eq < -1) {
    if(Noeud_equilibre(noeud->droite) > 0) {
      noeud->droite = Noeud_rotation_droite(arbre, noeud->droite);
    }
    return Noeud_rotation_gauche(arbre, noeud);
  }
  return noeud;
}

static Noeud * Noeud_inserer(Arbre * arbre, Noeud * noeud, const char * mot, Resultat * res) {
  int cmp = 0;
  if(noeud == NULL) {
    Noeud * nouveau = NULL;
    if((nouveau = Noeud_alloc(mot)) == NULL) {
      *res = RES_ERREUR;
      return NULL;
    }
    *res = RES_OK;
    Arbre_signaler(arbre, ETAPE_INSERTION, nouveau->mot);
    return nouveau;
  }
  cmp = Arbre_comparer(arbre, mot, noeud);
  if(cmp < 0) {
    noeud->gauche = Noeud_inserer(arbre, noeud->gauche, mot, res);
  } else if(cmp > 0) {
    noeud->droite = Noeud_inserer(arbre, noeud->droite, mot, res);
  } else {
    *res = RES_ABSENT;
    return noeud;
  }
  Noeud_maj_hauteur(noeud);
  return Noeud_equilibrer(arbre, noeud);
}

static Resultat Arbre_ajouter(void * s, const char * mot) {
  Arbre * arbre = (Arbre *)s;
  Resultat res = RES_ERREUR;
  arbre->racine = Noeud_inserer(arbre, arbre->racine, mot, &res);
  if(res == RES_OK) {
    ++(arbre->nb_mots);
  }
  return res;
}

static Resultat Arbre_chercher(void * s, const char * mot) {
  Arbre * arbre = (Arbre *)s;
  Noeud * current = arbre->racine;
  int cmp = 0;
  while(current != NULL) {
    cmp = Arbre_comparer(arbre, mot, current);
    if(cmp == 0) {
      Arbre_signaler(arbre, ETAPE_TROUVE, current->mot);
      return RES_OK;
    }
    current = (cmp < 0) ? current->gauche : current->droite;
  }
  return RES_ABSENT;
}

static size_t Arbre_taille(void * s) {
  return ((Arbre *)s)->nb_mots;
}

static long Arbre_operations(void * s) {
  return ((Arbre *)s)->nb_comparaisons;
}

static void Noeud_detruire(Noeud * noeud) {
  if(noeud == NULL) {
    return;
  }
  Noeud_detruire(noeud->gauche);
  Noeud_detruire(noeud->droite);
  free(noeud->mot);
  free(noeud);
}

static void Arbre_detruire(void * s) {
  Arbre * arbre = (Arbre *)s;
  if(arbre == NULL) {
    return;
  }
  Noeud_detruire(arbre->racine);
  free(arbre);
}

static void Noeud_parcourir(Noeud * noeud, int profondeur, int * rang, VisiteurMot f, void * contexte) {
  if(noeud == NULL) {
    return;
  }
  Noeud_parcourir(noeud->gauche, profondeur + 1, rang, f, contexte);
  f(noeud->mot, profondeur, *rang, contexte);
  ++(*rang);
  Noeud_parcourir(noeud->droite, profondeur + 1, rang, f, contexte);
}

static void Arbre_parcourir(void * s, VisiteurMot f, void * contexte) {
  Arbre * arbre = (Arbre *)s;
  int rang = 0;
  Noeud_parcourir(arbre->racine, 0, &rang, f, contexte);
}

static void Arbre_observer(void * s, ObservateurEtape f, void * contexte) {
  Arbre * arbre = (Arbre *)s;
  arbre->observateur = f;
  arbre->contexte = contexte;
}

static Noeud * Noeud_extraire_min(Arbre * arbre, Noeud * noeud, Noeud ** min) {
  if(noeud->gauche == NULL) {
    *min = noeud;
    return noeud->droite;
  }
  noeud->gauche = Noeud_extraire_min(arbre, noeud->gauche, min);
  Noeud_maj_hauteur(noeud);
  return Noeud_equilibrer(arbre, noeud);
}

static Noeud * Noeud_supprimer(Arbre * arbre, Noeud * noeud, const char * mot, Resultat * res) {
  Noeud * remplacant = NULL;
  int cmp = 0;
  if(noeud == NULL) {
    *res = RES_ABSENT;
    return NULL;
  }
  cmp = Arbre_comparer(arbre, mot, noeud);
  if(cmp < 0) {
    noeud->gauche = Noeud_supprimer(arbre, noeud->gauche, mot, res);
  } else if(cmp > 0) {
    noeud->droite = Noeud_supprimer(arbre, noeud->droite, mot, res);
  } else {
    *res = RES_OK;
    Arbre_signaler(arbre, ETAPE_SUPPRESSION, noeud->mot);
    if(noeud->gauche == NULL || noeud->droite == NULL) {

      remplacant = (noeud->gauche != NULL) ? noeud->gauche : noeud->droite;
      free(noeud->mot);
      free(noeud);
      return remplacant;
    }

    noeud->droite = Noeud_extraire_min(arbre, noeud->droite, &remplacant);
    free(noeud->mot);
    noeud->mot = remplacant->mot;
    free(remplacant);
  }
  Noeud_maj_hauteur(noeud);
  return Noeud_equilibrer(arbre, noeud);
}

static Resultat Arbre_supprimer(void * s, const char * mot) {
  Arbre * arbre = (Arbre *)s;
  Resultat res = RES_ABSENT;
  arbre->racine = Noeud_supprimer(arbre, arbre->racine, mot, &res);
  if(res == RES_OK) {
    --(arbre->nb_mots);
  }
  return res;
}

static const Structure fiche = {
  "AVL",
  Arbre_creer,
  Arbre_ajouter,
  Arbre_chercher,
  Arbre_supprimer,
  Arbre_taille,
  Arbre_operations,
  Arbre_detruire,
  Arbre_parcourir,
  Arbre_observer
};

const Structure * structure_plugin(void) {
  return &fiche;
}
