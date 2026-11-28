#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parking.h"
#include "sauvegarde.h"

#define CAPACITE 5
#define FICHIER "data/parking.dat"

static void lireLigne(const char *invite, char *buf, size_t n) {
    printf("%s", invite);
    if (!fgets(buf, n, stdin)) { buf[0] = '\0'; return; }
    buf[strcspn(buf, "\n")] = '\0';
}

static int lireEntier(const char *invite) {
    char buf[32];
    lireLigne(invite, buf, sizeof buf);
    return atoi(buf);
}

static void menu(void) {
    printf("\n===== PARKING INTELLIGENT =====\n"
           "1. Entree d'un vehicule\n"
           "2. Sortie d'un vehicule\n"
           "3. Etat du parking\n"
           "4. Afficher la file d'attente\n"
           "5. Rechercher un vehicule\n"
           "6. Statistiques\n"
           "7. Sauvegarder\n"
           "8. Charger\n"
           "9. Lister les vehicules\n"
           "0. Quitter\n");
}

int main(void) {
    Parking p;
    if (!initParking(&p, CAPACITE)) { fprintf(stderr, "Erreur memoire\n"); return 1; }
    if (chargerParking(&p, FICHIER)) printf("Donnees chargees depuis %s\n", FICHIER);

    int choix;
    do {
        menu();
        choix = lireEntier("Choix : ");
        char plaque[LEN_PLAQUE], nom[LEN_NOM];
        switch (choix) {
            case 1: {
                lireLigne("Plaque : ", plaque, sizeof plaque);
                if (!plaque[0]) { printf("Plaque invalide.\n"); break; }
                lireLigne("Proprietaire : ", nom, sizeof nom);
                int t = lireEntier("Type (0=voiture, 1=moto, 2=camion) : ");
                if (t < 0 || t > 2) { printf("Type invalide.\n"); break; }
                int r = entrerVehicule(&p, creerVehicule(plaque, (TypeVehicule)t, nom));
                if (r == -1) printf("Erreur : ce vehicule est deja present.\n");
                else if (r == -2) printf("Erreur memoire.\n");
                break;
            }
            case 2:
                lireLigne("Plaque : ", plaque, sizeof plaque);
                if (!sortirVehicule(&p, plaque)) printf("Vehicule introuvable dans le parking.\n");
                break;
            case 3: afficherEtat(&p); break;
            case 4: afficherFile(&p.attente); break;
            case 5:
                lireLigne("Plaque : ", plaque, sizeof plaque);
                rechercherVehicule(&p, plaque);
                break;
            case 6: afficherStats(&p.stats, p.capacite, placesOccupees(&p)); break;
            case 7:
                printf(sauvegarderParking(&p, FICHIER) ? "Sauvegarde OK.\n" : "Echec de la sauvegarde.\n");
                break;
            case 8:
                printf(chargerParking(&p, FICHIER) ? "Chargement OK.\n" : "Echec du chargement.\n");
                break;
            case 9: afficherVehicules(&p); break;
            case 0: printf("Au revoir.\n"); break;
            default: printf("Choix invalide.\n");
        }
    } while (choix != 0);

    detruireParking(&p);
    return 0;
}
