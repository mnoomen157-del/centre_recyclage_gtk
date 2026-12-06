#include "NoeudABR.h"
#include "type_dechet.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

NoeudABR *racineABR = NULL;

NoeudABR *insererABR(NoeudABR *r, int id, int index) {
    if (!r) {
        NoeudABR *n = calloc(1, sizeof(NoeudABR));
        n->id = id;
        n->index = index;
        return n;
    }
    if (id < r->id) r->gauche = insererABR(r->gauche, id, index);
    else if (id > r->id) r->droite = insererABR(r->droite, id, index);
    return r;
}

NoeudABR *rechercherABR(NoeudABR *r, int id, int *etapes) {
    int n = 0;
    while (r) {
        n++;
        if (id == r->id) break;
        r = (id < r->id) ? r->gauche : r->droite;
    }
    if (etapes) *etapes = n;
    return r;
}

NoeudABR *minABR(NoeudABR *r) {
    while (r && r->gauche) r = r->gauche;
    return r;
}

NoeudABR *supprimerABR(NoeudABR *r, int id) {
    if (!r) return NULL;
    if (id < r->id) r->gauche = supprimerABR(r->gauche, id);
    else if (id > r->id) r->droite = supprimerABR(r->droite, id);
    else {
        if (!r->gauche) {
            NoeudABR *d = r->droite;
            free(r);
            return d;
        }
        if (!r->droite) {
            NoeudABR *g = r->gauche;
            free(r);
            return g;
        }
        NoeudABR *succ = minABR(r->droite);
        r->id = succ->id;
        r->index = succ->index;
        r->droite = supprimerABR(r->droite, succ->id);
    }
    return r;
}

void reconstruireABR(void) {
    while (racineABR) racineABR = supprimerABR(racineABR, racineABR->id);
    for (int i = 0; i < nb_types; i++) {
        racineABR = insererABR(racineABR, catalogue[i].id, i);
    }
}

void libererABR(NoeudABR *r) {
    if (!r) return;
    libererABR(r->gauche);
    libererABR(r->droite);
    free(r);
}

int idx_type_dechet(int id) {
    NoeudABR *n = rechercherABR(racineABR, id, NULL);
    return n ? n->index : -1;
}

void retirer_type_du_catalogue(int id) {
    int idx = idx_type_dechet(id);
    if (idx < 0 || idx >= nb_types) return;
    for (int i = idx; i < nb_types - 1; i++) {
        catalogue[i] = catalogue[i + 1];
    }
    nb_types--;
    reconstruireABR();
}

void parcours_ABR_infixe_texte(NoeudABR *r, char *buf, int max_len) {
    if (!r || !buf) return;
    parcours_ABR_infixe_texte(r->gauche, buf, max_len);
    char ligne[128];
    snprintf(ligne, sizeof ligne, "  [Noeud ABR] ID=%d -> Index=%d (%s)\n",
             r->id, r->index, catalogue[r->index].nom);
    if ((int)(strlen(buf) + strlen(ligne) + 1) < max_len) {
        strcat(buf, ligne);
    }
    parcours_ABR_infixe_texte(r->droite, buf, max_len);
}
