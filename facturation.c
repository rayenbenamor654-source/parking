#include <stdio.h>
#include <math.h>
#include "facturation.h"

#define MINUTES_GRATUITES 15.0
static const double TARIF_HORAIRE[] = { 1.500, 0.800, 4.000 }; /* DT/h : voiture, moto, camion */

double calculerTarif(TypeVehicule type, double duree_sec) {
    double minutes = duree_sec / 60.0;
    if (minutes <= MINUTES_GRATUITES) return 0.0;
    double heures = ceil(minutes / 60.0);
    return heures * TARIF_HORAIRE[type];
}

void afficherTicket(const Vehicule *v, double duree_sec, double montant) {
    int total = (int)duree_sec;
    printf("----------- TICKET -----------\n");
    printf(" Plaque  : %s (%s)\n", v->plaque, nomType(v->type));
    printf(" Duree   : %d min %d s\n", total / 60, total % 60);
    printf(" Montant : %.3f DT\n", montant);
    printf("------------------------------\n");
}
