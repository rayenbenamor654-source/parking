#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parking.h"
#include "facturation.h"

int initParking(Parking *p, int capacite) {
    p->places = calloc(capacite, sizeof(Place));
    if (!p->places) return 0;
    p->capacite = capacite;
    for (int i = 0; i < capacite; i++) p->places[i].numero = i + 1;
    initFile(&p->attente);
    initStats(&p->stats);
    return 1;
}

void detruireParking(Parking *p) {
    viderFile(&p->attente);
    free(p->places);
    p->places = NULL;
    p->capacite = 0;
}

int placesOccupees(const Parking *p) {
    int n = 0;
    for (int i = 0; i < p->capacite; i++) n += p->places[i].occupee;
    return n;
}

int placesDisponibles(const Parking *p) { return p->capacite - placesOccupees(p); }

int trouverPlace(const Parking *p, const char *plaque) {
    for (int i = 0; i < p->capacite; i++)
        if (p->places[i].occupee && strcmp(p->places[i].vehicule.plaque, plaque) == 0)
            return i;
    return -1;
}

int affecterPlace(Parking *p, const Vehicule *v) {
    for (int i = 0; i < p->capacite; i++) {
        if (!p->places[i].occupee) {
            p->places[i].occupee = 1;
            p->places[i].vehicule = *v;
            return p->places[i].numero;
        }
    }
    return -1;
}

int libererPlace(Parking *p, const char *plaque, Vehicule *out) {
    int i = trouverPlace(p, plaque);
    if (i < 0) return 0;
    if (out) *out = p->places[i].vehicule;
    p->places[i].occupee = 0;
    memset(&p->places[i].vehicule, 0, sizeof(Vehicule));
    return 1;
}

void afficherEtat(const Parking *p) {
    printf("===== ETAT DU PARKING (%d/%d occupees, %d libres) =====\n",
           placesOccupees(p), p->capacite, placesDisponibles(p));
    for (int i = 0; i < p->capacite; i++) {
        printf(" Place %2d : ", p->places[i].numero);
        if (p->places[i].occupee) printf("OCCUPEE (%s)\n", p->places[i].vehicule.plaque);
        else printf("libre\n");
    }
    if (!fileVide(&p->attente)) printf(" -> %d vehicule(s) en attente\n", p->attente.taille);
}

int entrerVehicule(Parking *p, Vehicule v) {
    if (trouverPlace(p, v.plaque) >= 0 || fileContient(&p->attente, v.plaque))
        return -1;
    v.heure_entree = time(NULL);
    if (placesDisponibles(p) > 0) {
        int num = affecterPlace(p, &v);
        p->stats.nb_entrees++;
        printf("Vehicule %s gare a la place %d.\n", v.plaque, num);
        return 1;
    }
    if (!enfiler(&p->attente, v)) return -2;
    if (p->attente.taille > p->stats.max_file) p->stats.max_file = p->attente.taille;
    printf("Parking complet : %s place en file d'attente (position %d).\n",
           v.plaque, p->attente.taille);
    return 0;
}

int sortirVehicule(Parking *p, const char *plaque) {
    Vehicule v;
    if (!libererPlace(p, plaque, &v)) return 0;

    double duree = difftime(time(NULL), v.heure_entree);
    double montant = calculerTarif(v.type, duree);
    p->stats.nb_sorties++;
    p->stats.total_duree_sec += duree;
    p->stats.recettes += montant;
    afficherTicket(&v, duree, montant);

    /* Le premier vehicule de la file prend automatiquement la place liberee */
    Vehicule suivant;
    if (defiler(&p->attente, &suivant)) {
        suivant.heure_entree = time(NULL);
        int num = affecterPlace(p, &suivant);
        p->stats.nb_entrees++;
        printf("Vehicule %s sort de la file et prend la place %d.\n", suivant.plaque, num);
    }
    return 1;
}

void rechercherVehicule(const Parking *p, const char *plaque) {
    int i = trouverPlace(p, plaque);
    if (i >= 0) {
        printf("Trouve dans le parking, place %d :\n", p->places[i].numero);
        afficherVehicule(&p->places[i].vehicule);
        return;
    }
    int pos = positionDansFile(&p->attente, plaque);
    if (pos) printf("Vehicule %s en file d'attente, position %d.\n", plaque, pos);
    else printf("Vehicule %s introuvable.\n", plaque);
}

void afficherVehicules(const Parking *p) {
    printf("Vehicules presents :\n");
    int n = 0;
    for (int i = 0; i < p->capacite; i++)
        if (p->places[i].occupee) { afficherVehicule(&p->places[i].vehicule); n++; }
    if (!n) printf("  (aucun)\n");
}
