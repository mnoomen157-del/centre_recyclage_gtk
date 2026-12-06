#include "file.h"
#include "type_dechet.h"
#include "NoeudABR.h"
#include "pile.h"
#include <stdio.h>
#include <stdlib.h>

NoeudFile *teteFile = NULL;
NoeudFile *queueFile = NULL;

void enfiler_lot(Apport *lot) {
    if (!lot) return;
    NoeudFile *n = calloc(1, sizeof(NoeudFile));
    n->lot = lot;
    if (!queueFile) {
        teteFile = queueFile = n;
    } else {
        queueFile->suivant = n;
        queueFile = n;
    }
}

Apport *defiler_lot(void) {
    if (!teteFile) return NULL;
    NoeudFile *tmp = teteFile;
    Apport *lot = tmp->lot;
    teteFile = teteFile->suivant;
    if (!teteFile) queueFile = NULL;
    free(tmp);
    return lot;
}

void retirer_de_la_file(Apport *lot) {
    NoeudFile *prev = NULL, *curr = teteFile;
    while (curr) {
        if (curr->lot == lot) {
            if (prev) prev->suivant = curr->suivant;
            else teteFile = curr->suivant;
            if (curr == queueFile) queueFile = prev;
            free(curr);
            return;
        }
        prev = curr;
        curr = curr->suivant;
    }
}

int traiter_prochain_lot(const char *superviseur, int *alerte_declenchee, char *msg, int msg_len) {
    if (alerte_declenchee) *alerte_declenchee = 0;
    Apport *lot = defiler_lot();
    if (!lot) {
        if (msg) snprintf(msg, msg_len, "La file d'attente FIFO est vide : aucun lot pret.");
        return 0;
    }
    int idx = idx_type_dechet(lot->id_type);
    if (idx < 0) {
        if (msg) snprintf(msg, msg_len, "Erreur : type de dechet associe introuvable.");
        return 0;
    }

    catalogue[idx].stock_actuel += lot->poids_net;
    lot->statut = 2;
    char log_msg[140];
    snprintf(log_msg, sizeof log_msg, "VALORISATION (Superviseur: %s)", superviseur);
    empiler_action(lot, log_msg);

    int alerte = verifier_alerte_saturation(idx);
    if (alerte_declenchee) *alerte_declenchee = alerte;

    if (msg) {
        if (alerte) {
            snprintf(msg, msg_len,
                     "Lot #%d valorise par %s (+%.2f kg de '%s') — ALERTE : Bac rempli a %.1f%% (>= 80%%) !",
                     lot->id, superviseur, lot->poids_net, catalogue[idx].nom, taux_remplissage_bac(idx));
        } else {
            snprintf(msg, msg_len,
                     "Lot #%d valorise avec succes par %s : +%.2f kg de '%s' ajoutes au stock.",
                     lot->id, superviseur, lot->poids_net, catalogue[idx].nom);
        }
    }
    return 1;
}

int taille_file_attente(void) {
    int count = 0;
    for (NoeudFile *curr = teteFile; curr; curr = curr->suivant) count++;
    return count;
}

void liberer_file(void) {
    while (teteFile) {
        NoeudFile *tmp = teteFile->suivant;
        free(teteFile);
        teteFile = tmp;
    }
    queueFile = NULL;
}
