#include <stdio.h>
#include <string.h>
#include "vehicule.h"

Vehicule creerVehicule(const char *plaque, TypeVehicule type, const char *proprietaire) {
    Vehicule v;
    memset(&v, 0, sizeof v);
    strncpy(v.plaque, plaque, LEN_PLAQUE - 1);
    strncpy(v.proprietaire, proprietaire, LEN_NOM - 1);
    v.type = type;
    v.heure_entree = time(NULL);
    return v;
}

const char *nomType(TypeVehicule t) {
    switch (t) {
        case VOITURE: return "Voiture";
        case MOTO:    return "Moto";
        case CAMION:  return "Camion";
    }
    return "Inconnu";
}

void afficherVehicule(const Vehicule *v) {
    char buf[32];
    strftime(buf, sizeof buf, "%d/%m/%Y %H:%M:%S", localtime(&v->heure_entree));
    printf("  Plaque: %-12s Type: %-8s Proprietaire: %-20s Entree: %s\n",
           v->plaque, nomType(v->type), v->proprietaire, buf);
}
