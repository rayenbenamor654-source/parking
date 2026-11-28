#include <stdio.h>
#include <stdlib.h>
#include "sauvegarde.h"

int sauvegarderParking(const Parking *p, const char *chemin) {
    FILE *f = fopen(chemin, "wb");
    if (!f) return 0;
    int ok = 1;
    ok &= fwrite(&p->capacite, sizeof(int), 1, f) == 1;
    ok &= fwrite(&p->stats, sizeof(Stats), 1, f) == 1;
    ok &= fwrite(p->places, sizeof(Place), p->capacite, f) == (size_t)p->capacite;
    ok &= fwrite(&p->attente.taille, sizeof(int), 1, f) == 1;
    for (Noeud *n = p->attente.tete; n; n = n->suivant)
        ok &= fwrite(&n->v, sizeof(Vehicule), 1, f) == 1;
    fclose(f);
    return ok;
}

int chargerParking(Parking *p, const char *chemin) {
    FILE *f = fopen(chemin, "rb");
    if (!f) return 0;
    int cap, taille = 0;
    Stats st;
    if (fread(&cap, sizeof(int), 1, f) != 1 || cap <= 0 || cap > 100000 ||
        fread(&st, sizeof(Stats), 1, f) != 1) { fclose(f); return 0; }

    Parking tmp;
    if (!initParking(&tmp, cap)) { fclose(f); return 0; }
    tmp.stats = st;
    int ok = fread(tmp.places, sizeof(Place), cap, f) == (size_t)cap
          && fread(&taille, sizeof(int), 1, f) == 1;
    for (int i = 0; ok && i < taille; i++) {
        Vehicule v;
        ok = fread(&v, sizeof v, 1, f) == 1 && enfiler(&tmp.attente, v);
    }
    fclose(f);
    if (!ok) { detruireParking(&tmp); return 0; }

    detruireParking(p);
    *p = tmp;
    return 1;
}
