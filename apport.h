#ifndef APPORT_H
#define APPORT_H

typedef struct Apport {
    int id;
    int id_type;
    char source[50];
    char operateur[30];
    char date[20];
    float poids_brut;
    float poids_net;
    float poids_refus;
    int statut; /* 0 = Recu (a trier), 1 = Trie (en file), 2 = Valorise, 3 = Rejete */
    struct Apport *suivant;
} Apport;

extern Apport *teteApports;

Apport *creer_apport(int id, int id_type, const char *source, const char *operateur, const char *date, float poids_brut, char *msg, int msg_len);
Apport *rechercher_apport(int id);
int trier_apport(int id, float taux_impurete, const char *agent_tri, char *msg, int msg_len);
int supprimer_apport(int id, char *msg, int msg_len);
const char *libelle_statut_apport(int statut);
void liberer_apports(void);

#endif
