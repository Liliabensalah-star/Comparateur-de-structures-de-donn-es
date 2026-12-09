/* FICHIER : src/main.c */
/**
 * @file main.c
 * @brief Programme principal du comparateur de structures de données.
 * @author Lilia BEN SALAH et Javerichalle MFINA (tâche L, intégration du prototype)
 *
 * Étapes :
 *   1. charger les plugins .so (liste, AVL, table de hachage) ;
 *   2. lire et mélanger le dictionnaire (graine 42) ;
 *   3. lancer le banc de test, qui écrit resultats/mesures.csv ;
 *   4. relire le CSV et ouvrir la fenêtre des courbes.
 *
 * Utilisation :
 *   ./comparateur                 mesures complètes, puis courbes
 *   ./comparateur -r              mesures rapides (démonstration), puis courbes
 *   ./comparateur -c              courbes seulement (relit le dernier CSV)
 *   ./comparateur -i              mode interactif (dessin et animation des structures)
 *   ./comparateur -d fichier      utilise un autre dictionnaire
 *   ./comparateur -h              aide
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "plugins.h"
#include "dictionnaire.h"
#include "benchmark.h"
#include "affichage.h"
#include "animation.h"

#define DICO_DEFAUT "/usr/share/dict/french"
#define CHEMIN_CSV "resultats/mesures.csv"
#define NB_PLUGINS_MAX 16
#define GRAINE 42

/* Ce que l'utilisateur a demandé sur la ligne de commande */
typedef struct Options Options;
struct Options {
  const char * dictionnaire;
  int rapide;            /* 1 : peu de tailles et une seule répétition */
  int courbes_seulement; /* 1 : pas de mesures, on relit le CSV existant */
  int interactif;        /* 1 : mode interactif, sans mesures ni courbes */
};

/* Affiche l'aide */
/* Complexité : O(1) */
static void afficher_aide(const char * programme) {
  printf("Utilisation : %s [-r] [-c] [-i] [-d dictionnaire]\n", programme);
  printf("  -r  mesures rapides (1000, 5000, 10000 mots, 1 repetition)\n");
  printf("  -c  courbes seulement : relit %s sans refaire les mesures\n", CHEMIN_CSV);
  printf("  -i  mode interactif : taper un mot, l'ajouter, le chercher ou le supprimer pas a pas\n");
  printf("  -d  dictionnaire a utiliser (defaut : %s)\n", DICO_DEFAUT);
}

/* Lit les options ; renvoie 1 si on continue, 0 si l'aide a été affichée (-h), -1 si erreur */
/* Complexité : O(argc) */
static int lire_options(int argc, char * argv[], Options * options) {
  int i;
  options->dictionnaire = DICO_DEFAUT;
  options->rapide = 0;
  options->courbes_seulement = 0;
  options->interactif = 0;
  for(i = 1; i < argc; ++i) {
    if(strcmp(argv[i], "-r") == 0) {
      options->rapide = 1;
    } else if(strcmp(argv[i], "-c") == 0) {
      options->courbes_seulement = 1;
    } else if(strcmp(argv[i], "-i") == 0) {
      options->interactif = 1;
    } else if(strcmp(argv[i], "-d") == 0 && i + 1 < argc) {
      options->dictionnaire = argv[++i];
    } else if(strcmp(argv[i], "-h") == 0) {
      afficher_aide(argv[0]);
      return 0;
    } else {
      fprintf(stderr, "Option inconnue : %s\n", argv[i]);
      afficher_aide(argv[0]);
      return -1;
    }
  }
  return 1;
}

/* Les plugins à charger : une structure de données = un fichier .so */
/* Ajouter une structure = écrire son plugin et l'ajouter à cette liste */
static const char * CHEMINS_PLUGINS[] = {
  "./plugins/liste.so",
  "./plugins/avl.so",
  "./plugins/hachage.so"
};
#define NB_PLUGINS (int)(sizeof(CHEMINS_PLUGINS) / sizeof(CHEMINS_PLUGINS[0]))

/* Charge les plugins de la liste ; renvoie le nombre de plugins chargés */
/* Complexité : O(nb_max) */
static int charger_plugins(Plugin plugins[], int nb_max) {
  int nb_charges = 0;
  int i;
  for(i = 0; i < NB_PLUGINS && i < nb_max; ++i) {
    if(Plugin_charger(&plugins[nb_charges], CHEMINS_PLUGINS[i])) {
      printf("Plugin charge : %-8s (%s)\n", plugins[nb_charges].fiche->nom, CHEMINS_PLUGINS[i]);
      ++nb_charges;
    }
  }
  return nb_charges;
}

/* Ferme tous les plugins */
/* Complexité : O(nb) */
static void fermer_plugins(Plugin plugins[], int nb) {
  int i;
  for(i = 0; i < nb; ++i) {
    Plugin_fermer(&plugins[i]);
  }
}

/* Charge les plugins et le dictionnaire, puis lance les mesures */
/* Renvoie 1 si le CSV a été écrit, 0 sinon */
/* Complexité : celle du banc de test */
static int mesurer(const Options * options) {
  static const size_t tailles_completes[] = {1000, 5000, 10000, 50000, 100000, 0};
  static const size_t tailles_rapides[] = {1000, 5000, 10000};
  Config config;
  Plugin plugins[NB_PLUGINS_MAX];
  Dictionnaire * dico = NULL;
  int nb_plugins = 0;
  int nb_lignes = 0;

  if((nb_plugins = charger_plugins(plugins, NB_PLUGINS_MAX)) == 0) {
    fprintf(stderr, "Aucun plugin dans plugins/ : lancez d'abord \"make plugins\"\n");
    return 0;
  }
  if((dico = Dictionnaire_charger(options->dictionnaire)) == NULL) {
    fermer_plugins(plugins, nb_plugins);
    return 0;
  }
  Dictionnaire_melanger(dico, GRAINE);
  printf("Dictionnaire : %lu mots (%s, melanges avec la graine %d)\n",
         (unsigned long)dico->nb_mots, options->dictionnaire, GRAINE);

  if(options->rapide) {
    config.tailles = tailles_rapides;
    config.nb_tailles = 3;
    config.repetitions = 1;
  } else {
    config.tailles = tailles_completes;
    config.nb_tailles = 6;
    config.repetitions = 5;
  }
  config.limite_ms = 2000.0;

  nb_lignes = Benchmark_lancer(plugins, nb_plugins, dico, &config, CHEMIN_CSV);
  if(nb_lignes > 0) {
    printf("%d mesures ecrites dans %s\n", nb_lignes, CHEMIN_CSV);
  }

  Dictionnaire_free(&dico);
  fermer_plugins(plugins, nb_plugins);
  return nb_lignes > 0;
}

/* Relit le CSV et ouvre la fenêtre des courbes */
/* Renvoie 1 si tout s'est bien passé, 0 sinon */
/* Complexité : celle de l'affichage */
static int afficher(void) {
  Releves * releves = NULL;
  int ok = 0;
  if((releves = Releves_charger(CHEMIN_CSV)) == NULL) {
    fprintf(stderr, "Pas de mesures : lancez d'abord \"./comparateur\" ou \"./comparateur -r\"\n");
    return 0;
  }
  printf("Courbes : 1/2/3 operation, T temps/comparaisons, L echelle, Echap pour quitter\n");
  ok = Affichage_courbes(releves);
  Releves_free(&releves);
  return ok;
}

/* Charge les plugins et ouvre le mode interactif */
/* Renvoie 1 si tout s'est bien passé, 0 sinon */
/* Complexité : celle des opérations demandées */
static int interactif(void) {
  Plugin plugins[NB_PLUGINS_MAX];
  int nb_plugins = 0;
  int ok = 0;
  if((nb_plugins = charger_plugins(plugins, NB_PLUGINS_MAX)) == 0) {
    fprintf(stderr, "Aucun plugin dans plugins/ : lancez d'abord \"make plugins\"\n");
    return 0;
  }
  printf("Mode interactif : lettres pour taper, 1 ajouter, 2 chercher, 3 supprimer, Tab structure, Echap quitter\n");
  ok = Animation_interactif(plugins, nb_plugins);
  fermer_plugins(plugins, nb_plugins);
  return ok;
}

int main(int argc, char * argv[]) {
  Options options;
  int lecture = lire_options(argc, argv, &options);
  if(lecture <= 0) {
    exit(lecture == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
  }
  if(options.interactif) {
    exit(interactif() ? EXIT_SUCCESS : EXIT_FAILURE);
  }
  if(!options.courbes_seulement && !mesurer(&options)) {
    exit(EXIT_FAILURE);
  }
  if(!afficher()) {
    exit(EXIT_FAILURE);
  }
  exit(EXIT_SUCCESS);
}