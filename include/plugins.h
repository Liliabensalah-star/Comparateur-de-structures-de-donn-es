#ifndef DEF_HEADER_PLUGINS
#define DEF_HEADER_PLUGINS

#include "structure.h"

typedef struct Plugin Plugin;
struct Plugin {
  void * poignee;
  const Structure * fiche;
};

int Plugin_charger(Plugin * plugin, const char * chemin);

void Plugin_fermer(Plugin * plugin);

#endif
