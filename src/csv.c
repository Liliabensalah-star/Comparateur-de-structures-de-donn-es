#include "csv.h"
#include <stdio.h>

FILE * Csv_ouvrir(const char * chemin) {
  FILE * fichier = NULL;
  if((fichier = fopen(chemin, "w")) == NULL) {
    fprintf(stderr, "Csv_ouvrir : impossible de creer %s\n", chemin);
    return NULL;
  }
  fprintf(fichier, "structure,operation,nb_mots,temps_ms,nb_comparaisons\n");
  return fichier;
}

void Csv_ecrire(FILE * fichier, const Mesure * mesure) {
  fprintf(fichier, "%s,%s,%lu,%.3f,%ld\n",
          mesure->structure,
          Benchmark_nom_operation(mesure->operation),
          (unsigned long)mesure->nb_mots,
          mesure->temps_ms,
          mesure->nb_comparaisons);
}

void Csv_fermer(FILE ** fichier) {
  if(*fichier != NULL) {
    fclose(*fichier);
  }
  *fichier = NULL;
}
