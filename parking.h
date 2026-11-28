#ifndef PARKING_H
#define PARKING_H
#include "vehicule.h"
#include "file_attente.h"
#include "stats.h"

typedef struct {
    int numero;
    int occupee;          /* 0 libre, 1 occupee */
    Vehicule vehicule;
} Place;

typedef struct {
    Place *places;
    int capacite;
    File attente;
    Stats stats;
} Parking;

int  initParking(Parking *p, int capacite);
void detruireParking(Parking *p);

/* places */
int  placesOccupees(const Parking *p);
int  placesDisponibles(const Parking *p);
int  trouverPlace(const Parking *p, const char *plaque);   /* index ou -1 */
int  affecterPlace(Parking *p, const Vehicule *v);          /* numero ou -1 */
int  libererPlace(Parking *p, const char *plaque, Vehicule *out);
void afficherEtat(const Parking *p);

/* entrees / sorties */
int  entrerVehicule(Parking *p, Vehicule v);   /* 1 gare, 0 file, -1 doublon, -2 erreur */
int  sortirVehicule(Parking *p, const char *plaque); /* 1 ok, 0 introuvable */

/* vehicules */
void rechercherVehicule(const Parking *p, const char *plaque);
void afficherVehicules(const Parking *p);

#endif
