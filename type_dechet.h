#ifndef TYPE_DECHET_H
#define TYPE_DECHET_H

#define MAX_TYPES 50

typedef struct {
    int id;
    char nom[50];
    char categorie[30];
    float stock_actuel;
    float capacite_max;
    float prix_valorisation;
    int etat; /* 0 = Normal, 1 = Alerte saturation (>= 80%) */
} TypeDechet;

extern TypeDechet catalogue[];
extern int nb_types;

void initialiser_catalogue_defaut(void);
int ajouter_type_dechet(int id, const char *nom, const char *categorie, float capacite_max, float prix_kg, char *msg, int msg_len);
float taux_remplissage_bac(int idx);
int verifier_alerte_saturation(int idx);
int vider_bac_type_dechet(int id, float *poids_vide, float *revenu_genere, char *msg, int msg_len);

#endif
