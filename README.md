<div align="center">

# Comparateur de structures de données

**Liste chaînée · Table de hachage · Arbre AVL**

Projet final de Langage C · ESGI Paris · Bachelor 2 · Classe 2A3 · 2026-2027

Groupe 8 · Lilia Ben Salah et Javerichalle MFINA · Enseignant : Kevin Trancho

</div>

---

## Sommaire

1. [Le projet](#le-projet)
2. [Installation et lancement](#installation-et-lancement)
3. [Fonctionnalités](#fonctionnalités)
4. [Architecture du code](#architecture-du-code)
5. [Choix techniques](#choix-techniques)
6. [Résultats](#résultats)
7. [Tests et qualité](#tests-et-qualité)
8. [Qui a fait quoi](#qui-a-fait-quoi)
9. [Organisation et planning](#organisation-et-planning)
10. [Difficultés rencontrées et ce que nous avons appris](#difficultés-rencontrées-et-ce-que-nous-avons-appris)
11. [Documents du projet](#documents-du-projet)

---

## Le projet

Le programme compare les performances de **trois structures de données** écrites en langage C.

Il charge le dictionnaire français (346 244 mots), range les mots dans chaque structure, puis **mesure le temps et le nombre de comparaisons** pour l'ajout, la recherche et la suppression, sur des volumes croissants. Les résultats sont écrits dans un fichier **CSV** et affichés sous forme de **courbes** dans une fenêtre SDL.

| Structure | Principe | Recherche d'un mot |
|---|---|---|
| **Liste chaînée** | Les mots se suivent, chacun pointe vers le suivant | Parcours un par un, O(n) |
| **Table de hachage** | Un calcul sur le mot donne directement sa case | Accès direct en moyenne, O(1) |
| **Arbre AVL** | Arbre de recherche qui reste toujours équilibré | Descente gauche / droite, O(log n) |

> [!NOTE]
> **Objectif :** vérifier par la mesure quelle structure est la plus adaptée selon la quantité de données, et expliquer les écarts observés.

---

## Installation et lancement

Le projet se compile avec **gcc sous Linux** (Debian ou Ubuntu, 64 bits).

```bash
sudo apt install build-essential git valgrind libsdl1.2-dev libsdl-gfx1.2-dev wfrench
```

Le détail de l'installation est dans **[docs/INSTALLATION.pdf](docs/INSTALLATION.pdf)**.

### Compiler

```bash
make            # le programme ./comparateur et les 3 plugins (plugins/*.so)
make plugins    # seulement les plugins
make clean      # supprime tout ce qui a été compilé
```

### Lancer

```bash
./comparateur -r             # mesures rapides (quelques secondes), puis courbes : pour une démonstration
./comparateur                # mesures complètes (quelques minutes), puis courbes
./comparateur -c             # courbes seulement, à partir du dernier resultats/mesures.csv
./comparateur -i             # mode interactif : dessin et animation des structures
./comparateur -d fichier     # utilise un autre dictionnaire (défaut : /usr/share/dict/french)
./comparateur -h             # aide
```

Dans la fenêtre des courbes : **1 / 2 / 3** choisit l'opération (ajout, recherche, suppression), **T** passe du temps au nombre de comparaisons, **L** passe en échelle logarithmique, **Échap** quitte.

Dans le mode interactif (`-i`) : on **tape un mot**, puis **1** l'ajoute, **2** le cherche, **3** le supprime ; **Tab** passe à la structure suivante (AVL, Hachage, Liste), **Retour arrière** efface une lettre, **Échap** quitte. Chaque étape de l'opération s'affiche l'une après l'autre, avec sa couleur : visite (jaune), trouvé (vert), insertion (bleu), suppression (rouge), rotation (violet), et le nombre de comparaisons.

---

## Fonctionnalités

| Fonctionnalité | État |
|---|---|
| Interface commune aux trois structures (`structure.h`) : créer, ajouter, chercher, supprimer, détruire, parcourir, observer | ✅ |
| Chaque structure est un **plugin `.so`** chargé au lancement avec `dlopen` | ✅ |
| Liste chaînée : ajout, recherche, suppression | ✅ |
| Table de hachage : ajout, recherche, suppression, agrandissement automatique | ✅ |
| Arbre AVL : ajout, recherche, **suppression**, rotations simples et doubles | ✅ |
| Lecture du dictionnaire (ligne par ligne) et mélange avec une graine fixe | ✅ |
| Banc de test : 5 répétitions, temps moyen et nombre de comparaisons | ✅ |
| Export des mesures en CSV | ✅ |
| Fenêtre SDL : courbes, temps ou comparaisons, échelle linéaire ou logarithmique | ✅ |
| Dessin des structures et animations pas à pas (visite, trouvé, insertion, suppression, rotation) | ✅ |
| Mode interactif : ajouter, chercher ou supprimer un mot à la main, dans la structure choisie | ✅ |

---

## Architecture du code

```
include/     les en-têtes : l'interface de chaque module
src/         le programme principal et ses modules
plugins/     une structure de données = un fichier .c = un plugin .so
tests/       un programme de test par module
data/        petits fichiers de test (mots, CSV d'exemple)
docs/        PERT, Gantt, installation, spécifications
```

| Module | Rôle |
|---|---|
| `include/structure.h` | **Le contrat commun** : la « fiche » `Structure`, un ensemble de pointeurs de fonctions que chaque plugin remplit |
| `plugins/liste.c`, `hachage.c`, `avl.c` | Les trois structures, compilées en `.so` (`-fPIC -shared`) |
| `src/plugins.c` | Ouvre un `.so` (`dlopen`), récupère sa fiche (`dlsym`), vérifie qu'elle est complète |
| `src/dictionnaire.c` | Lit les mots du fichier et les mélange (Fisher-Yates, graine 42) |
| `src/benchmark.c` | Chronomètre chaque opération et compte les comparaisons |
| `src/csv.c` | Écrit les mesures dans `resultats/mesures.csv` |
| `src/affichage.c` | Relit le CSV et dessine les courbes avec SDL 1.2 et SDL_gfx |
| `src/animation.c` | Mode interactif : dessine la structure avec `parcourir` et rejoue les étapes envoyées par `observer` |
| `src/main.c` | Enchaîne le tout : plugins → dictionnaire → mesures → courbes |

> [!TIP]
> **La généricité est le cœur du projet.** Le banc de test et l'affichage ne connaissent aucune structure : ils n'utilisent que la fiche de `structure.h`. `main.c` charge **tous les `.so` du dossier `plugins/`** : ajouter une quatrième structure revient à déposer un nouveau plugin, sans modifier le reste du code.

---

## Choix techniques

### Une interface commune en plugins
Avant d'écrire la moindre structure, nous avons fixé ensemble l'interface `structure.h` et les règles communes (document **[docs/specifications.md](docs/specifications.md)**). Chacune a ensuite pu avancer seule sans attendre l'autre. Les fonctions internes de chaque plugin sont `static` : seule `structure_plugin()` est visible.

### Le comptage des comparaisons
Le temps dépend de la machine, le nombre de comparaisons non. Chaque plugin compte **chaque `strcmp`**, et rien d'autre (le calcul du hachage et les rotations ne comptent pas). C'est ce qui permet de comparer les structures à la théorie.

### Le protocole de mesure
- Le dictionnaire est trié : on le **mélange** (Fisher-Yates) avec une **graine fixe (42)**. Les trois structures reçoivent exactement le même ordre, et les mesures sont reproductibles.
- Pour chaque taille (1 000, 5 000, 10 000, 50 000, 100 000 mots, puis tout le dictionnaire) : on ajoute les N mots, on les cherche tous, puis on les supprime tous.
- La série est faite **5 fois** ; on garde le temps moyen, mesuré avec `clock_gettime(CLOCK_MONOTONIC)` (une horloge qui ne recule jamais).
- Une structure qui dépasse 2 secondes s'arrête aux tailles suivantes : la liste chaînée s'arrête après 50 000 mots.

### L'arbre AVL
- **Ajout** récursif : la fonction renvoie la nouvelle racine du sous-arbre, ce qui permet de rééquilibrer en remontant.
- **Rotations** : après chaque ajout ou suppression, la différence de hauteur entre gauche et droite doit rester entre -1 et +1. Sinon, une rotation simple ou double répare l'arbre (4 cas : gauche-gauche, gauche-droite, droite-droite, droite-gauche).
- **Suppression** en 3 cas : une feuille est libérée ; un nœud à 1 enfant est remplacé par cet enfant ; un nœud à 2 enfants prend le mot de son **successeur** (le plus petit mot à sa droite), puis on retire ce successeur.
- **Parcours infixe** (gauche, nœud, droite) : les mots sortent dans l'ordre alphabétique.

### La table de hachage et la liste chaînée
La table utilise la fonction de hachage vue en cours et **double de taille** quand elle contient autant de mots que de cases. La suppression dans la liste et dans la table utilise un **double pointeur**, ce qui traite le premier élément sans cas particulier.

---

## Résultats

Recherche de tous les mots ajoutés, dictionnaire français mélangé, moyenne de 5 répétitions :

| Nombre de mots | Liste chaînée | Arbre AVL | Table de hachage |
|---|---|---|---|
| 1 000 | 5,6 ms | 0,25 ms | 0,14 ms |
| 10 000 | 478 ms | 5,1 ms | 2,6 ms |
| 50 000 | 9 332 ms | 30 ms | 9,6 ms |
| 346 244 (tout) | arrêtée (trop lente) | 669 ms | 90 ms |
| **Comparaisons par mot** | **≈ n / 2** | **≈ 18** | **≈ 1,3** |

Les nombres de comparaisons confirment la théorie :
- **Liste** : 1 250 025 000 comparaisons pour 50 000 mots, soit n² / 2 en tout : O(n) par mot.
- **AVL** : environ 17,8 comparaisons par mot sur 346 244 mots, pour log₂(346 244) ≈ 18,4 : O(log n). Les rotations gardent l'arbre équilibré (sans elles, 10 000 mots triés donneraient une profondeur de 9 999 ; avec, elle est de 13).
- **Table de hachage** : environ 1,3 comparaison par mot : O(1) en moyenne.

> [!NOTE]
> Les temps varient légèrement d'une exécution à l'autre (la machine virtuelle fait d'autres choses en même temps). Les nombres de comparaisons, eux, sont exacts et identiques à chaque lancement.

---

## Tests et qualité

- Le code compile **sans aucun warning** avec `-Wall -Wextra -std=gnu11`.
- **valgrind** ne signale **aucune fuite ni erreur** sur les programmes de test.
- Chaque module a son programme de test dans `tests/` :

| Test | Ce qu'il vérifie |
|---|---|
| `test_liste.c`, `test_hachage.c` | Ajout, doublons, recherche, suppression, compteur, parcours |
| `test_avl.c` | Ajout, recherche, rotations (simple, double, 10 000 mots triés), suppression (3 cas, 5 000 suppressions, arbre vidé) |
| `test_plugins.c` | Chargement des 3 plugins, refus propre d'un plugin absent |
| `test_dictionnaire.c` | Lignes vides, lignes trop longues, fichier vide, mélange |
| `test_benchmark.c` | Comparaisons calculées à la main (liste, 1 000 mots : 499 500 à l'ajout), format du CSV |
| `test_affichage.c` | Lecture du CSV et dessin des courbes |
| `test_animation.c` | Mode interactif : touches simulées sur les 3 structures (ajout, doublon, recherche, suppression, effacement, Tab, Échap) |

Exemple :

```bash
make plugins
gcc -Wall -Wextra -std=gnu11 -Iinclude tests/test_avl.c -o test_avl -ldl && ./test_avl
```

---

## Qui a fait quoi

| Tâche | Contenu | Réalisée par | Pull Request |
|---|---|---|---|
| A | Environnement de travail (VM Debian, gcc, valgrind, SDL) | Chacune | — |
| C | Spécifications communes, interface `structure.h` | Les deux | sur `main` |
| B | Arborescence, `Makefile`, `.gitignore` | **Lilia** | #2 |
| E | Liste chaînée : ajout, recherche | Javerichalle | #3 |
| F | Arbre AVL : ajout, recherche, parcours | **Lilia** | #2 |
| G | Table de hachage | Javerichalle | #4 |
| H | Arbre AVL : rotations | **Lilia** | #5 |
| D | Lecture du dictionnaire | Javerichalle | #6, #8 |
| I | Chargement des plugins `.so` | **Lilia** | #7 |
| J | Banc de test et export CSV | **Lilia** | #7 |
| K | Fenêtre SDL et courbes | Javerichalle | #9 |
| N | Suppression dans la liste et la table | Javerichalle | #10 |
| L | Programme principal `main.c` (intégration) | **Lilia**, relu par Javerichalle | #11 |
| O | Arbre AVL : suppression | **Lilia** | #12 |
| P | Dessin des structures et moteur d'animation | Javerichalle | #13 |
| R | Mode interactif | Javerichalle | #13 |
| — | README, PERT, Gantt, guide d'installation | Javerichalle (première version), Lilia (version finale) | #1, #12 |

Chaque Pull Request a été **relue et testée par l'autre** avant d'être fusionnée. L'historique git montre l'auteure de chaque commit.

---

## Organisation et planning

| Étape | Date limite | État |
|---|---|---|
| Choix du sujet | 14/10/2026 | ✅ Validé |
| Roadmap | 21/10/2026 | ✅ Rendue |
| Prototype | 18/11/2026 | ✅ Rendu |
| Rendu final | 09/12/2026 | ✅ Rendu |
| Soutenance | 10/12/2026 | ⏳ |

- **Planning** : un réseau PERT (ordre des tâches, dates au plus tôt et au plus tard, marges, chemin critique) et un diagramme de Gantt.
- **Git** : chacune travaille sur sa branche ; tout arrive sur `main` par une **Pull Request relue par l'autre**. Règle commune : aucun push direct ni force-push sur `main`, aucun historique réécrit, pour que le travail de chacune reste visible.
- **Spécifications communes** écrites avant de coder, pour ne pas dépendre l'une de l'autre.

### Réseau PERT

**[📄 Ouvrir le réseau PERT (PDF)](docs/PERT.pdf)**

### Diagramme de Gantt

<a href="docs/gantt.png"><img src="docs/gantt.png" alt="Diagramme de Gantt du projet" width="100%"></a>

---

## Difficultés rencontrées et ce que nous avons appris

### Difficultés
- **Le travail à deux avec git.** Au début, un force-push sur `main` a réécrit l'historique. Nous avons alors fixé une règle : tout passe par une Pull Request relue par l'autre, sans jamais réécrire l'historique. Travailler sur une seule branche par personne a aussi bloqué l'envoi d'une tâche tant que la Pull Request précédente n'était pas fusionnée.
- **Le réseau de la machine virtuelle.** En changeant de réseau (Wi-Fi de l'école, partage de connexion), la VM perdait la résolution des noms (`Could not resolve host: github.com`). Solution : carte réseau en mode NAT et serveur DNS fixé.
- **Le planning.** Certaines tâches ont pris du retard (rotations de l'AVL, chargement des plugins, banc de test). Le PERT a permis de voir lesquelles menaçaient le prototype et de les rattraper avant la date limite.
- **Le choix de la SDL.** Le Makefile utilisait d'abord SDL2 ; la relecture a permis de revenir à SDL 1.2 et SDL_gfx, la version installée et utilisée dans le cours.
- **Les animations.** Dessiner pendant une opération est risqué : la structure est à moitié modifiée (maillon décroché, rotation en cours). Solution : noter les étapes envoyées par `observer`, puis les rejouer une fois l'opération finie, sur une photo de la structure prise avant et après.

### Ce que nous avons appris
- Écrire une **interface générique** en C avec des pointeurs de fonctions, et charger du code pendant l'exécution avec `dlopen` et `dlsym`.
- Implémenter un **arbre AVL** complet (rotations simples et doubles, suppression avec successeur) et vérifier qu'il reste équilibré.
- **Mesurer** correctement des performances : graine fixe, répétitions, moyenne, et compter les comparaisons pour retrouver la complexité théorique.
- **Tester** chaque module séparément et vérifier la mémoire avec valgrind.
- **Travailler en équipe** avec git (branches, Pull Requests, relecture) et un planning PERT.

---

## Documents du projet

| Document | Contenu |
|---|---|
| [docs/specifications.md](docs/specifications.md) | Spécifications communes : interface, règles sur les mots, protocole de mesure, format CSV |
| [docs/PERT.pdf](docs/PERT.pdf) | Réseau PERT : ordre des tâches, dates, marges, chemin critique |
| [docs/gantt.png](docs/gantt.png) | Diagramme de Gantt : les tâches dans le temps |
| [docs/INSTALLATION.pdf](docs/INSTALLATION.pdf) | Préparer l'environnement de travail |