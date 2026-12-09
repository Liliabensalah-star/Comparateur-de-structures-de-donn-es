/* FICHIER : include/animation.h */
/**
 * @file animation.h
 * @brief Mode interactif : dessin des structures et animation pas à pas.
 * @author Javerichalle MFINA
 *
 * L'utilisateur tape un mot, puis l'ajoute, le cherche ou le supprime dans
 * la structure choisie. Chaque étape signalée par la structure (observer)
 * est montrée à l'écran : visite, trouvé, insertion, suppression, rotation.
 * Le dessin n'utilise que la fiche de structure.h (parcourir) : il marche
 * avec n'importe quel plugin.
 */
#ifndef DEF_HEADER_ANIMATION
#define DEF_HEADER_ANIMATION

#include "plugins.h"

/**
 * Ouvre la fenêtre du mode interactif avec les plugins déjà chargés.
 * Touches : lettres = taper le mot, 1 ajouter, 2 chercher, 3 supprimer,
 * Tab = structure suivante, Retour arrière = effacer, Échap = quitter.
 * Renvoie 1 si tout s'est bien passé, 0 en cas d'erreur.
 */
int Animation_interactif(Plugin plugins[], int nb_plugins);

#endif /* DEF_HEADER_ANIMATION */
