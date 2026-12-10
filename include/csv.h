#ifndef DEF_HEADER_CSV
#define DEF_HEADER_CSV

#include <stdio.h>
#include "benchmark.h"

FILE * Csv_ouvrir(const char * chemin);

void Csv_ecrire(FILE * fichier, const Mesure * mesure);

void Csv_fermer(FILE ** fichier);

#endif
