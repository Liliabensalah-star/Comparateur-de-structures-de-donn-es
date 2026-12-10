#include "plugins.h"
#include <stdio.h>
#include <dlfcn.h>

static int fiche_complete(const Structure * fiche) {
  return fiche->nom != NULL
      && fiche->creer != NULL
      && fiche->ajouter != NULL
      && fiche->chercher != NULL
      && fiche->supprimer != NULL
      && fiche->taille != NULL
      && fiche->operations != NULL
      && fiche->detruire != NULL
      && fiche->parcourir != NULL
      && fiche->observer != NULL;
}

int Plugin_charger(Plugin * plugin, const char * chemin) {
  const Structure * (*fonction)(void) = NULL;
  plugin->poignee = NULL;
  plugin->fiche = NULL;

  if((plugin->poignee = dlopen(chemin, RTLD_NOW)) == NULL) {
    fprintf(stderr, "Erreur d'ouverture du plugin \"%s\"\n%s\n", chemin, dlerror());
    return 0;
  }
  dlerror();
  if((fonction = (const Structure * (*)(void))dlsym(plugin->poignee, "structure_plugin")) == NULL) {
    fprintf(stderr, "Erreur : \"%s\" ne fournit pas structure_plugin\n%s\n", chemin, dlerror());
    Plugin_fermer(plugin);
    return 0;
  }
  if((plugin->fiche = fonction()) == NULL || !fiche_complete(plugin->fiche)) {
    fprintf(stderr, "Erreur : la fiche du plugin \"%s\" est incomplete\n", chemin);
    Plugin_fermer(plugin);
    return 0;
  }
  return 1;
}

void Plugin_fermer(Plugin * plugin) {
  if(plugin->poignee != NULL) {
    dlclose(plugin->poignee);
  }
  plugin->poignee = NULL;
  plugin->fiche = NULL;
}
