#ifndef FILE_ATTENTE_H
#define FILE_ATTENTE_H
#include "vehicule.h"

typedef struct Noeud {
    Vehicule v;
    struct Noeud *suivant;
} Noeud;

typedef struct {
    Noeud *tete, *queue;
    int taille;
} File;

void initFile(File *f);
int  fileVide(const File *f);
int  enfiler(File *f, Vehicule v);        /* 1 = ok, 0 = erreur malloc */
int  defiler(File *f, Vehicule *out);     /* 1 = ok, 0 = file vide */
int  fileContient(const File *f, const char *plaque);
int  positionDansFile(const File *f, const char *plaque); /* 1..n ou 0 */
void afficherFile(const File *f);
void viderFile(File *f);

#endif
