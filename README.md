# Arène de Défis Algorithmiques

Projet 4 du cours de C avancé : une arène de jeux dans le terminal, écrite en C (Code::Blocks, Windows).

Le joueur choisit un nom, joue à quatre défis, gagne des points et apparaît dans un classement. Après chaque partie, le programme propose un **bonus** : écrire soi-même un programme C qui résout le jeu. Le programme le compile, le teste automatiquement et donne des points supplémentaires.

## Lancer le projet

1. Ouvrir le projet dans Code::Blocks, puis *Build and run*.
2. Entrer son nom (un seul mot).
3. Choisir un défi dans le menu.

Pour l'option bonus, le compilateur `gcc` doit être accessible (dans le PATH).

## Le menu

| Choix | Fonction |
|-------|----------|
| 1 | Défi « Le Compte est Bon » |
| 2 | Défi « Mastermind Algorithmique » |
| 3 | Défi « Course de Robots » |
| 4 | Défi « Tri Ultime » |
| 5 | Classement des meilleurs joueurs |
| 6 | Profils des joueurs |
| 0 | Quitter |

Le classement et les profils sont sauvegardés dans `classement.txt` et `profils.txt` : on retrouve ses données à la session suivante.

## Les quatre défis

Dans chaque défi, le joueur **joue directement** (mode principal). À la fin de la partie, gagnée ou perdue, le programme propose le **bonus** : soumettre son propre programme C.

### 1. Le Compte est Bon (`compte.c`)
Atteindre un nombre cible (100 à 999) en combinant 6 nombres avec `+ - * /`, deux nombres à la fois. Chaque nombre s'utilise une fois, pas de résultat négatif, divisions exactes. Commande `h` pour un indice (calculé par un solveur récursif avec retour arrière).
- Score : 30 points, moins 10 par indice (minimum 5).
- Bonus : 40 points maximum, moins 5 par tentative supplémentaire (minimum 10).

### 2. Mastermind (`mastermind.c`)
Deviner un code secret de 4 chiffres (de 1 à 6) en 10 essais maximum. Chaque essai donne le nombre de chiffres bien placés et mal placés.
- Score : 30 points, moins 2 par essai supplémentaire (minimum 5).
- Bonus : 40 points maximum, selon le nombre moyen d'essais (minimum 10).

### 3. Course de Robots (`robots.c`)
Guider un robot de `S` à `E` dans un labyrinthe avec des mouvements `N`, `S`, `E`, `O`. Un parcours en largeur calcule le chemin le plus court, qui sert de référence.
- Score : 30 points maximum, selon la longueur du chemin comparée au plus court (minimum 5).
- Bonus : 50 points maximum (minimum 10).

### 4. Tri Ultime (`tri.c`)
Trier un tableau en échangeant deux valeurs à la fois (`i j`), avec le moins d'échanges possible.
- Score : 30 points maximum, selon le nombre d'échanges comparé au minimum possible (minimum 5).
- Bonus : 20 points maximum (minimum 5).

## Structures de données utilisées

| Élément | Où |
|---------|----|
| **Structures (`struct`)** | `Operation`, `TestCase` (compte), `Guess` (mastermind), `Maze`, `QNode`, `Queue`, `SNode` (robots), `TreeNode`, `SortTest` (tri), `Player`, `Profile` |
| **Listes chaînées** | `Operation` : les étapes de la solution (compte) ; `TestCase` : les cas de test (compte) ; le classement des joueurs |
| **Pile** | `Guess` : l'historique des essais, le dernier en haut (mastermind) ; `SNode` : remet les mouvements dans le bon ordre (robots) |
| **File** | `Queue` / `QNode` : la file du parcours en largeur (robots) |
| **Arbres** | `TreeNode` : arbre binaire de recherche qui donne le tableau trié de référence (tri) ; arbre des profils joueurs (menu 6) |
| **Pointeurs** | partout : `malloc` / `free`, paramètres `**` pour modifier le début d'une liste ou d'une pile, résultats renvoyés par pointeur |

Dans le code, les commentaires `[STRUCT]`, `[LISTE CHAINEE]`, `[PILE]`, `[FILE]`, `[ARBRE]` et `[POINTEUR]` indiquent où chaque élément est utilisé (utiliser la recherche de Code::Blocks).

## Organisation des fichiers

| Fichier | Rôle |
|---------|------|
| `main.c` | menu principal et boucle du programme |
| `compte.c/.h`, `mastermind.c/.h`, `robots.c/.h`, `tri.c/.h` | les quatre défis |
| `scores.c/.h` | joueurs et classement |
| `profils.c/.h` | profils des joueurs |
| `judge.c/.h` | compile et lance le programme C du joueur (option bonus) |
| `classement.txt`, `profils.txt` | sauvegardes |

## Option bonus : comment ça marche

1. Le joueur donne le chemin de son fichier `.c`.
2. Le programme le compile avec `gcc`. En cas d'erreur, les messages du compilateur sont affichés.
3. Le programme est lancé sur plusieurs cas de test (3 secondes maximum par cas).
4. Sa sortie est vérifiée étape par étape. Si tout est bon, des points sont ajoutés au classement.
