#ifndef SAUVEGARDE_H
#define SAUVEGARDE_H
#include "parking.h"

/* Module complementaire 2 : persistance binaire de l'etat complet. */
int sauvegarderParking(const Parking *p, const char *chemin);  /* 1 ok, 0 erreur */
int chargerParking(Parking *p, const char *chemin);            /* 1 ok, 0 erreur */

#endif
