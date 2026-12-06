#ifndef NOEUD_ABR_H
#define NOEUD_ABR_H

typedef struct NoeudABR {
    int id, index;
    struct NoeudABR *gauche, *droite;
} NoeudABR;

extern NoeudABR *racineABR;

NoeudABR *insererABR(NoeudABR *r, int id, int index);
NoeudABR *rechercherABR(NoeudABR *r, int id, int *etapes);
NoeudABR *minABR(NoeudABR *r);
NoeudABR *supprimerABR(NoeudABR *r, int id);
void reconstruireABR(void);
void libererABR(NoeudABR *r);
int idx_type_dechet(int id);
void retirer_type_du_catalogue(int id);
void parcours_ABR_infixe_texte(NoeudABR *r, char *buf, int max_len);

#endif
