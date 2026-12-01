# Gestion intelligente d'un parking

Projet de programmation C avancée 2026-2027.

Application GTK3 en C qui gère un parking de capacité limitée : véhicules, places,
entrées/sorties, file d'attente automatique, facturation, sauvegarde et statistiques.

## Fonctionnalités

### Interface graphique GTK3

- Affichage des places et de leur état
- Entrée d'un véhicule avec plaque, propriétaire et type
- Sortie d'un véhicule
- Recherche dans le parking ou la file d'attente
- Affichage de la file d'attente
- Statistiques d'utilisation et recettes
- Sauvegarde et chargement des données

Quand le parking est plein, le véhicule est placé dans la file d'attente. À chaque sortie,
le premier véhicule de la file prend automatiquement la place libérée.

### Modules

| Module | Fichiers | Structure de données |
|---|---|---|
| Gestion des véhicules | `vehicule.c/.h`, `parking.c` | `struct Vehicule` |
| Entrées et sorties | `parking.c` | Place et file FIFO |
| Places de stationnement | `parking.c/.h` | Tableau dynamique de `Place` |
| File d'attente | `file_attente.c/.h` | Liste chaînée FIFO |
| Facturation | `facturation.c/.h` | Tarif horaire par type |
| Sauvegarde | `sauvegarde.c/.h` | Fichier binaire `data/parking.dat` |
| Statistiques | `stats.c/.h` | `struct Stats` |

## Prérequis

### Linux/Debian/Ubuntu

```bash
sudo apt update
sudo apt install build-essential libgtk-3-dev
```

La compilation utilise le compilateur GCC et les bibliothèques de développement GTK3.

## Compilation et exécution

```bash
make
./parking
```

Pour supprimer les fichiers compilés :

```bash
make clean
```

La capacité du parking est définie par la constante `CAPACITE` dans `main.c`.

## Auteurs

- Nom 1
- Nom 2
