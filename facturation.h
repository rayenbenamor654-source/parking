#ifndef FACTURATION_H
#define FACTURATION_H
#include "vehicule.h"

/* Module complementaire 1 : tarification selon type et duree.
   15 min gratuites, puis toute heure entamee est facturee. */
double calculerTarif(TypeVehicule type, double duree_sec);
void afficherTicket(const Vehicule *v, double duree_sec, double montant);

#endif
