#include <stdio.h>
#include <string.h>
#include "stats.h"

void initStats(Stats *s) { memset(s, 0, sizeof *s); }

void afficherStats(const Stats *s, int capacite, int occupees) {
    double taux = capacite ? 100.0 * occupees / capacite : 0.0;
    double moy = s->nb_sorties ? s->total_duree_sec / s->nb_sorties / 60.0 : 0.0;
    printf("===== STATISTIQUES =====\n");
    printf("Taux d'occupation       : %.1f %% (%d/%d)\n", taux, occupees, capacite);
    printf("Entrees totales         : %d\n", s->nb_entrees);
    printf("Sorties totales         : %d\n", s->nb_sorties);
    printf("Duree moyenne           : %.2f min\n", moy);
    printf("Recettes totales        : %.3f DT\n", s->recettes);
    printf("Taille max de la file   : %d\n", s->max_file);
}
