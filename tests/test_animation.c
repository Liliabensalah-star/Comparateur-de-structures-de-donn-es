/* FICHIER : tests/test_animation.c */
/**
 * @file test_animation.c
 * @brief Test du mode interactif : on simule les touches au clavier.
 * @author Javerichalle MFINA
 *
 * Compilation (après make plugins) :
 *   gcc -Wall -Wextra -std=gnu11 -Iinclude tests/test_animation.c src/animation.c src/plugins.c -o test_animation -ldl -lSDL -lSDL_gfx
 * Lancement sans fenêtre visible : SDL_VIDEODRIVER=dummy ./test_animation
 */
#include <stdio.h>
#include <stdlib.h>
#include <SDL/SDL.h>
#include "animation.h"

#define NB_PLUGINS 3

static int nb_erreurs = 0;

/* Affiche OK ou ERREUR selon la condition */
/* Complexité : O(1) */
static void verifier(int condition, const char * message) {
  if(condition) {
    printf("OK      %s\n", message);
  } else {
    printf("ERREUR  %s\n", message);
    ++nb_erreurs;
  }
}

/* Met une touche dans la file d'événements, comme si on l'avait appuyée */
/* Complexité : O(1) */
static void appuyer(SDLKey touche, Uint16 lettre) {
  SDL_Event event;
  event.type = SDL_KEYDOWN;
  event.key.state = SDL_PRESSED;
  event.key.keysym.sym = touche;
  event.key.keysym.mod = KMOD_NONE;
  event.key.keysym.unicode = lettre;
  SDL_PushEvent(&event);
}

/* Tape un mot lettre par lettre, puis la touche de l'opération */
/* Complexité : O(longueur du mot) */
static void taper(const char * mot, SDLKey operation) {
  int i;
  for(i = 0; mot[i] != '\0'; ++i) {
    appuyer((SDLKey)mot[i], (Uint16)mot[i]);
  }
  appuyer(operation, 0);
}

int main() {
  const char * chemins[NB_PLUGINS] = {"./plugins/avl.so", "./plugins/hachage.so", "./plugins/liste.so"};
  Plugin plugins[NB_PLUGINS];
  int i, nb_charges = 0;

  for(i = 0; i < NB_PLUGINS; ++i) {
    nb_charges += Plugin_charger(&plugins[i], chemins[i]);
  }
  verifier(nb_charges == NB_PLUGINS, "chargement des 3 plugins");
  verifier(Animation_interactif(plugins, 0) == 0, "aucun plugin : refus propre");

  if(nb_charges == NB_PLUGINS && SDL_Init(SDL_INIT_VIDEO) == 0) {
    /* AVL : 3 ajouts (le 3e provoque une rotation), recherches, doublon, suppression */
    taper("lion", SDLK_1);
    taper("chat", SDLK_1);
    taper("abri", SDLK_1);
    taper("chat", SDLK_2);
    taper("ours", SDLK_2);
    taper("lion", SDLK_1);
    taper("chat", SDLK_3);
    appuyer(SDLK_3, 0);              /* rien de tapé : message, pas d'opération */
    taper("xyz", SDLK_UNKNOWN);
    appuyer(SDLK_BACKSPACE, 0);      /* efface le z */
    appuyer(SDLK_BACKSPACE, 0);
    appuyer(SDLK_BACKSPACE, 0);
    appuyer(SDLK_BACKSPACE, 0);      /* saisie déjà vide : sans effet */
    /* Table de hachage puis liste */
    appuyer(SDLK_TAB, 0);
    taper("chat", SDLK_1);
    taper("chat", SDLK_3);
    taper("chat", SDLK_3);
    appuyer(SDLK_TAB, 0);
    taper("lion", SDLK_1);
    taper("chat", SDLK_1);
    taper("lion", SDLK_3);
    appuyer(SDLK_ESCAPE, 0);
    verifier(Animation_interactif(plugins, NB_PLUGINS) == 1, "session simulee jusqu'a Echap");
  } else {
    verifier(0, "initialisation de SDL");
  }

  for(i = 0; i < NB_PLUGINS; ++i) {
    Plugin_fermer(&plugins[i]);
  }
  printf("Bilan : %d erreur(s)\n", nb_erreurs);
  exit(nb_erreurs == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
}
