#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "file_attente.h"

void initFile(File *f) { f->tete = f->queue = NULL; f->taille = 0; }

int fileVide(const File *f) { return f->tete == NULL; }

int enfiler(File *f, Vehicule v) {
    Noeud *n = malloc(sizeof *n);
    if (!n) return 0;
    n->v = v;
    n->suivant = NULL;
    if (f->queue) f->queue->suivant = n; else f->tete = n;
    f->queue = n;
    f->taille++;
    return 1;
}

int defiler(File *f, Vehicule *out) {
    if (fileVide(f)) return 0;
    Noeud *n = f->tete;
    *out = n->v;
    f->tete = n->suivant;
    if (!f->tete) f->queue = NULL;
    free(n);
    f->taille--;
    return 1;
}

int positionDansFile(const File *f, const char *plaque) {
    int pos = 1;
    for (Noeud *n = f->tete; n; n = n->suivant, pos++)
        if (strcmp(n->v.plaque, plaque) == 0) return pos;
    return 0;
}

int fileContient(const File *f, const char *plaque) {
    return positionDansFile(f, plaque) > 0;
}

void afficherFile(const File *f) {
    if (fileVide(f)) { printf("File d'attente vide.\n"); return; }
    printf("File d'attente (%d vehicule(s)) :\n", f->taille);
    int i = 1;
    for (Noeud *n = f->tete; n; n = n->suivant, i++) {
        printf(" #%d", i);
        afficherVehicule(&n->v);
    }
}

void viderFile(File *f) {
    Vehicule tmp;
    while (defiler(f, &tmp)) {}
}
