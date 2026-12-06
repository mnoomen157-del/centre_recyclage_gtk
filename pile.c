#include "pile.h"
#include "file.h"
#include "type_dechet.h"
#include "NoeudABR.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

NoeudPile *sommetPile = NULL;

void empiler_ou_maj_pile(Apport *lot, const char *action) {
    for (NoeudPile *p = sommetPile; p; p = p->suivant) {
        if (p->lot == lot) {
            snprintf(p->action, sizeof p->action, "%s", action);
            return;
        }
    }
    empiler_action(lot, action);
}

void empiler_action(Apport *lot, const char *action) {
    NoeudPile *n = calloc(1, sizeof(NoeudPile));
    n->lot = lot;
    snprintf(n->action, sizeof n->action, "%s", action);
    n->suivant = sommetPile;
    sommetPile = n;
}

void retirer_de_la_pile(Apport *lot) {
    NoeudPile *prev = NULL, *curr = sommetPile;
    while (curr) {
        if (curr->lot == lot) {
            NoeudPile *to_free = curr;
            curr = curr->suivant;
            if (prev) prev->suivant = curr;
            else sommetPile = curr;
            free(to_free);
        } else {
            prev = curr;
            curr = curr->suivant;
        }
    }
}

int depiler_et_annuler_derniere_action(char *msg, int msg_len) {
    if (!sommetPile) {
        if (msg) snprintf(msg, msg_len, "Journal d'audit vide : aucune operation a annuler.");
        return 0;
    }
    NoeudPile *top = sommetPile;
    Apport *lot = top->lot;

    if (lot && strncmp(top->action, "TRI EFFECTUE", 12) == 0 && lot->statut == 1) {
        retirer_de_la_file(lot);
        lot->statut = 0;
        lot->poids_net = 0.0f;
        lot->poids_refus = 0.0f;
        if (msg) snprintf(msg, msg_len, "[UNDO LIFO] Tri du lot #%d annule : retour a l'etat 'Recu (A trier)'.", lot->id);
    } else if (lot && strncmp(top->action, "VALORISATION", 12) == 0 && lot->statut == 2) {
        int idx = idx_type_dechet(lot->id_type);
        if (idx >= 0) {
            catalogue[idx].stock_actuel -= lot->poids_net;
            if (catalogue[idx].stock_actuel < 0.0f) catalogue[idx].stock_actuel = 0.0f;
            verifier_alerte_saturation(idx);
        }
        lot->statut = 1;
        enfiler_lot(lot);
        if (msg) snprintf(msg, msg_len, "[UNDO LIFO] Valorisation du lot #%d annulee : lot replace en file FIFO.", lot->id);
    } else if (lot && strncmp(top->action, "LOT REJETE", 10) == 0 && lot->statut == 3) {
        lot->statut = 0;
        lot->poids_net = 0.0f;
        lot->poids_refus = 0.0f;
        if (msg) snprintf(msg, msg_len, "[UNDO LIFO] Rejet du lot #%d annule : retour a l'etat 'Recu (A trier)'.", lot->id);
    } else {
        if (msg) snprintf(msg, msg_len, "[UNDO LIFO] Entree depilee du journal : '%s' (Lot #%d).",
                          top->action, lot ? lot->id : -1);
    }

    sommetPile = top->suivant;
    free(top);
    return 1;
}

void liberer_pile(void) {
    while (sommetPile) {
        NoeudPile *tmp = sommetPile->suivant;
        free(sommetPile);
        sommetPile = tmp;
    }
}
