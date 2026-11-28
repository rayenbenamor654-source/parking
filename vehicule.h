#ifndef VEHICULE_H
#define VEHICULE_H
#include <time.h>

#define LEN_PLAQUE 16
#define LEN_NOM 50

typedef enum { VOITURE = 0, MOTO = 1, CAMION = 2 } TypeVehicule;

typedef struct {
    char plaque[LEN_PLAQUE];
    TypeVehicule type;
    char proprietaire[LEN_NOM];
    time_t heure_entree;
} Vehicule;

Vehicule creerVehicule(const char *plaque, TypeVehicule type, const char *proprietaire);
const char *nomType(TypeVehicule t);
void afficherVehicule(const Vehicule *v);

#endif
