#ifndef STATS_H
#define STATS_H

typedef struct {
    int nb_entrees;
    int nb_sorties;
    double total_duree_sec;
    double recettes;
    int max_file;
} Stats;

void initStats(Stats *s);
void afficherStats(const Stats *s, int capacite, int occupees);

#endif
