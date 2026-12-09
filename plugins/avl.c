/* FICHIER : plugins/avl.c */
/**
 * @file avl.c
 * @brief Plugin : arbre AVL de mots.
 * @author Lilia BEN SALAH
 *
 * Tâche F : ajout et recherche.
 * Tâche H : rotations (Noeud_equilibrer) : l'arbre reste équilibré.
 * Tâche O : suppression (Noeud_supprimer), l'arbre reste équilibré.
 */
#include "structure.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Un nœud : un mot, sa hauteur et ses deux sous-arbres */
typedef struct Noeud Noeud;
struct Noeud {
  char * mot;
  int hauteur;      /* 1 pour une feuille */
  Noeud * gauche;   /* mots plus petits (ordre de strcmp) */
  Noeud * droite;   /* mots plus grands */
};

/* L'arbre : la racine et les compteurs */
typedef struct Arbre Arbre;
struct Arbre {
  Noeud * racine;
  size_t nb_mots;
  long nb_comparaisons;
  ObservateurEtape observateur;
  void * contexte;
};

/* Crée un arbre vide. Renvoie NULL si la mémoire manque. */
/* Complexité : O(1) */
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

/* Prévient l'observateur d'une étape, s'il y en a un */
/* Complexité : O(1) */
static void Arbre_signaler(Arbre * arbre, TypeEtape type, const char * mot) {
  if(arbre->observateur != NULL) {
    arbre->observateur(type, mot, arbre->contexte);
  }
}

/* Compare le mot cherché au mot d'un nœud, en comptant la comparaison */
/* Renvoie < 0 si mot est avant, 0 si égal, > 0 si mot est après */
/* Complexité : O(1) (hors longueur des mots) */
static int Arbre_comparer(Arbre * arbre, const char * mot, Noeud * noeud) {
  ++(arbre->nb_comparaisons);
  Arbre_signaler(arbre, ETAPE_VISITE, noeud->mot);
  return strcmp(mot, noeud->mot);
}

/* Allocation d'une feuille contenant une copie du mot */
/* Complexité : O(1) */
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

/* Hauteur d'un sous-arbre (0 s'il est vide) */
/* Complexité : O(1) */
static int Noeud_hauteur(const Noeud * noeud) {
  return (noeud == NULL) ? 0 : noeud->hauteur;
}

/* Recalcule la hauteur d'un nœud à partir de ses deux enfants */
/* Complexité : O(1) */
static void Noeud_maj_hauteur(Noeud * noeud) {
  int hg = Noeud_hauteur(noeud->gauche);
  int hd = Noeud_hauteur(noeud->droite);
  noeud->hauteur = 1 + (hg > hd ? hg : hd);
}

/* Équilibre d'un nœud : hauteur gauche - hauteur droite */
/* > 1 : trop haut à gauche, < -1 : trop haut à droite */
/* Complexité : O(1) */
static int Noeud_equilibre(const Noeud * noeud) {
  return Noeud_hauteur(noeud->gauche) - Noeud_hauteur(noeud->droite);
}

/* Rotation à droite autour de y : son enfant gauche x devient la racine */
/*        y                x        */
/*       / \              / \       */
/*      x   C     ->     A   y      */
/*     / \                  / \     */
/*    A   B                B   C    */
/* Complexité : O(1) */
static Noeud * Noeud_rotation_droite(Arbre * arbre, Noeud * y) {
  Noeud * x = y->gauche;   /* x va monter */
  y->gauche = x->droite;   /* B change de parent : de x vers y */
  x->droite = y;           /* y descend à droite de x */
  Noeud_maj_hauteur(y);    /* y d'abord : il est maintenant sous x */
  Noeud_maj_hauteur(x);    /* puis x, dont la hauteur dépend de y */
  Arbre_signaler(arbre, ETAPE_ROTATION, y->mot);
  return x;                /* x est la nouvelle racine de ce sous-arbre */
}

/* Rotation à gauche autour de x : son enfant droit y devient la racine */
/*      x                    y      */
/*     / \                  / \     */
/*    A   y       ->       x   C    */
/*       / \              / \       */
/*      B   C            A   B      */
/* Complexité : O(1) */
static Noeud * Noeud_rotation_gauche(Arbre * arbre, Noeud * x) {
  Noeud * y = x->droite;   /* y va monter */
  x->droite = y->gauche;   /* B change de parent : de y vers x */
  y->gauche = x;           /* x descend à gauche de y */
  Noeud_maj_hauteur(x);    /* x d'abord : il est maintenant sous y */
  Noeud_maj_hauteur(y);    /* puis y */
  Arbre_signaler(arbre, ETAPE_ROTATION, x->mot);
  return y;                /* y est la nouvelle racine de ce sous-arbre */
}

/* Rééquilibre un nœud après un ajout et renvoie la racine du sous-arbre */
/* Complexité : O(1) (au plus deux rotations) */
static Noeud * Noeud_equilibrer(Arbre * arbre, Noeud * noeud) {
  int eq = Noeud_equilibre(noeud);
  if(eq > 1) {                                    /* trop haut à gauche */
    if(Noeud_equilibre(noeud->gauche) < 0) {      /* cas gauche-droite */
      noeud->gauche = Noeud_rotation_gauche(arbre, noeud->gauche);
    }
    return Noeud_rotation_droite(arbre, noeud);   /* cas gauche-gauche */
  }
  if(eq < -1) {                                   /* trop haut à droite */
    if(Noeud_equilibre(noeud->droite) > 0) {      /* cas droite-gauche */
      noeud->droite = Noeud_rotation_droite(arbre, noeud->droite);
    }
    return Noeud_rotation_gauche(arbre, noeud);   /* cas droite-droite */
  }
  return noeud;                                   /* déjà équilibré */
}

/* Range le mot dans le sous-arbre, le rééquilibre et renvoie sa nouvelle racine */
/* *res reçoit RES_OK, RES_ABSENT (doublon) ou RES_ERREUR (mémoire) */
/* Complexité : O(log n) grâce à l'équilibrage */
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

/* Ajoute une copie du mot, les doublons sont refusés */
/* Complexité : O(h) */
static Resultat Arbre_ajouter(void * s, const char * mot) {
  Arbre * arbre = (Arbre *)s;
  Resultat res = RES_ERREUR;
  arbre->racine = Noeud_inserer(arbre, arbre->racine, mot, &res);
  if(res == RES_OK) {
    ++(arbre->nb_mots);
  }
  return res;
}

/* Indique si le mot est présent dans l'arbre */
/* Complexité : O(h) */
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

/* Renvoie le nombre de mots rangés */
/* Complexité : O(1) */
static size_t Arbre_taille(void * s) {
  return ((Arbre *)s)->nb_mots;
}

/* Renvoie le nombre de comparaisons faites depuis la création */
/* Complexité : O(1) */
static long Arbre_operations(void * s) {
  return ((Arbre *)s)->nb_comparaisons;
}

/* Libère un sous-arbre : les enfants d'abord, puis le nœud */
/* Complexité : O(n) */
static void Noeud_detruire(Noeud * noeud) {
  if(noeud == NULL) {
    return;
  }
  Noeud_detruire(noeud->gauche);
  Noeud_detruire(noeud->droite);
  free(noeud->mot);
  free(noeud);
}

/* Libère tous les nœuds, leurs mots, puis l'arbre */
/* Complexité : O(n) */
static void Arbre_detruire(void * s) {
  Arbre * arbre = (Arbre *)s;
  if(arbre == NULL) {
    return;
  }
  Noeud_detruire(arbre->racine);
  free(arbre);
}

/* Parcours infixe : les mots sortent dans l'ordre alphabétique */
/* ligne = profondeur (racine = 0), colonne = rang alphabétique */
/* Complexité : O(n) */
static void Noeud_parcourir(Noeud * noeud, int profondeur, int * rang, VisiteurMot f, void * contexte) {
  if(noeud == NULL) {
    return;
  }
  Noeud_parcourir(noeud->gauche, profondeur + 1, rang, f, contexte);
  f(noeud->mot, profondeur, *rang, contexte);
  ++(*rang);
  Noeud_parcourir(noeud->droite, profondeur + 1, rang, f, contexte);
}

/* Donne chaque mot et sa place à la fonction f (pour le dessin) */
/* Complexité : O(n) */
static void Arbre_parcourir(void * s, VisiteurMot f, void * contexte) {
  Arbre * arbre = (Arbre *)s;
  int rang = 0;
  Noeud_parcourir(arbre->racine, 0, &rang, f, contexte);
}

/* Branche (ou débranche si f vaut NULL) la fonction d'animation */
/* Complexité : O(1) */
static void Arbre_observer(void * s, ObservateurEtape f, void * contexte) {
  Arbre * arbre = (Arbre *)s;
  arbre->observateur = f;
  arbre->contexte = contexte;
}

/* Détache le plus petit nœud d'un sous-arbre (le plus à gauche) */
/* *min reçoit ce nœud ; renvoie la nouvelle racine du sous-arbre, rééquilibrée */
/* Aucune comparaison de mots : on suit seulement les pointeurs gauche */
/* Complexité : O(log n) */
static Noeud * Noeud_extraire_min(Arbre * arbre, Noeud * noeud, Noeud ** min) {
  if(noeud->gauche == NULL) {
    *min = noeud;
    return noeud->droite;   /* l'enfant droit (ou NULL) prend sa place */
  }
  noeud->gauche = Noeud_extraire_min(arbre, noeud->gauche, min);
  Noeud_maj_hauteur(noeud);
  return Noeud_equilibrer(arbre, noeud);
}

/* Retire le mot du sous-arbre, le rééquilibre et renvoie sa nouvelle racine */
/* *res reçoit RES_OK, ou RES_ABSENT si le mot n'était pas là */
/* Complexité : O(log n) grâce à l'équilibrage */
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
      /* 0 ou 1 enfant : l'enfant (ou NULL) remonte à la place du nœud */
      remplacant = (noeud->gauche != NULL) ? noeud->gauche : noeud->droite;
      free(noeud->mot);
      free(noeud);
      return remplacant;
    }
    /* 2 enfants : le plus petit mot de droite (le successeur) prend la place */
    noeud->droite = Noeud_extraire_min(arbre, noeud->droite, &remplacant);
    free(noeud->mot);
    noeud->mot = remplacant->mot;   /* on récupère son mot, sans le recopier */
    free(remplacant);               /* puis on libère seulement le nœud */
  }
  Noeud_maj_hauteur(noeud);
  return Noeud_equilibrer(arbre, noeud);
}

/* Retire le mot de l'arbre et libère sa copie */
/* Complexité : O(log n) */
static Resultat Arbre_supprimer(void * s, const char * mot) {
  Arbre * arbre = (Arbre *)s;
  Resultat res = RES_ABSENT;
  arbre->racine = Noeud_supprimer(arbre, arbre->racine, mot, &res);
  if(res == RES_OK) {
    --(arbre->nb_mots);
  }
  return res;
}

/* La fiche de l'AVL, remplie avec nos fonctions */
static const Structure fiche = {
  "AVL",              /* nom */
  Arbre_creer,        /* creer */
  Arbre_ajouter,      /* ajouter */
  Arbre_chercher,     /* chercher */
  Arbre_supprimer,    /* supprimer */
  Arbre_taille,       /* taille */
  Arbre_operations,   /* operations */
  Arbre_detruire,     /* detruire */
  Arbre_parcourir,    /* parcourir */
  Arbre_observer      /* observer */
};

/* Fonction récupérée par le programme avec dlsym */
const Structure * structure_plugin(void) {
  return &fiche;
}