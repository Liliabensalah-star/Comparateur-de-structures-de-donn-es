#ifndef DEF_HEADER_BENCHMARK
#define DEF_HEADER_BENCHMARK

#include <stdio.h>
#include "structure.h"
#include "plugins.h"
#include "dictionnaire.h"

typedef enum {
  OP_AJOUT,
  OP_RECHERCHE,
  OP_SUPPRESSION,
  NB_OPERATIONS
} Operation;

typedef struct Mesure Mesure;
struct Mesure {
  const char * structure;
  Operation operation;
  size_t nb_mots;
  double temps_ms;
  long nb_comparaisons;
};

typedef struct Config Config;
struct Config {
  const size_t * tailles;
  int nb_tailles;
  int repetitions;
  double limite_ms;
};

const char * Benchmark_nom_operation(Operation operation);

int Benchmark_serie(const Structure * st, char ** mots, size_t nb_mots, int repetitions, Mesure mesures[NB_OPERATIONS]);

int Benchmark_lancer(const Plugin plugins[], int nb_plugins, const Dictionnaire * dico, const Config * config, const char * chemin_csv);

#endif
