#ifndef STATS_H
#define STATS_H

typedef struct {
    int total_lots;
    int nb_recus;
    int nb_en_file;
    int nb_valorises;
    int nb_rejetes;
    int nb_alertes_bacs;
    float poids_brut_total;
    float poids_net_valorise;
    float poids_refus_total;
    float taux_valorisation;
    float valeur_economique_dt;
} StatsGlobales;

StatsGlobales calculer_statistiques_globales(void);

#endif
