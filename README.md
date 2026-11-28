# Gestion intelligente d'un parking

Projet de programmation C avancée 2026-2027.

Application console en C qui gère un parking de capacité limitée : véhicules, places,
entrées/sorties, file d'attente automatique et statistiques.

## Fonctionnalités

### Modules obligatoires
| Module | Fichiers | Structure de données |
|---|---|---|
| Gestion des véhicules | `vehicule.c/.h`, `parking.c` | `struct Vehicule` |
| Entrées et sorties | `parking.c` (`entrerVehicule`, `sortirVehicule`) | - |
| Places de stationnement | `parking.c/.h` | Tableau dynamique de `Place` |
| File d'attente | `file_attente.c/.h` | File FIFO en liste chaînée |
| Statistiques | `stats.c/.h` | `struct Stats` |

Quand le parking est plein, le véhicule est mis en file d'attente. À chaque sortie, le
premier véhicule de la file prend automatiquement la place libérée.

### Modules complémentaires
1. **Facturation** (`facturation.c/.h`)
   - *Besoin* : un parking réel doit facturer le stationnement.
   - *Fonctionnalités* : tarif horaire par type de véhicule, 15 min gratuites, heure entamée due, ticket de sortie, recettes cumulées dans les statistiques.
   - *Structure* : tableau de tarifs indexé par `TypeVehicule`.
   - *Sous-programmes* : `calculerTarif` (logique pure, testable) et `afficherTicket` (affichage séparé).
2. **Sauvegarde / chargement** (`sauvegarde.c/.h`)
   - *Besoin* : ne pas perdre l'état du parking à la fermeture du programme.
   - *Fonctionnalités* : sauvegarde et rechargement binaire (places, file, statistiques) ; chargement automatique au démarrage.
   - *Structure* : fichier binaire `data/parking.dat` (`fwrite`/`fread`).
   - *Sous-programmes* : `sauvegarderParking`, `chargerParking` (validation des données lues).

## Organisation
```
include/   fichiers d'en-tête (.h)
src/       code source (.c)
data/      fichier de sauvegarde
Makefile
```

## Compilation et exécution
```bash
make
./parking
```
La capacité se règle avec la constante `CAPACITE` dans `src/main.c`.

## Auteurs
- Nom 1
- Nom 2
