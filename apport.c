#include "apport.h"
#include "type_dechet.h"
#include "NoeudABR.h"
#include "file.h"
#include "pile.h"
#include <stdio.h>
#include <stdlib.h>

Apport *teteApports = NULL;

Apport *rechercher_apport(int id) {
    for (Apport *curr = teteApports; curr; curr = curr->suivant) {
        if (curr->id == id) return curr;
    }
    return NULL;
}

Apport *creer_apport(int id, int id_type, const char *source, const char *operateur, const char *date, float poids_brut, char *msg, int msg_len) {
    if (id <= 0) {
        if (msg) snprintf(msg, msg_len, "Erreur : l'ID de l'apport doit etre positif.");
        return NULL;
    }
    if (rechercher_apport(id)) {
        if (msg) snprintf(msg, msg_len, "Erreur : un apport avec l'ID %d existe deja.", id);
        return NULL;
    }
    if (idx_type_dechet(id_type) == -1) {
        if (msg) snprintf(msg, msg_len, "Erreur : type de dechet ID %d inexistant.", id_type);
        return NULL;
    }
    if (poids_brut <= 0.0f) {
        if (msg) snprintf(msg, msg_len, "Erreur : le poids brut doit etre > 0 kg.");
        return NULL;
    }

    Apport *n = calloc(1, sizeof(Apport));
    n->id = id;
    n->id_type = id_type;
    snprintf(n->source, sizeof n->source, "%s", source);
    snprintf(n->operateur, sizeof n->operateur, "%s", operateur);
    snprintf(n->date, sizeof n->date, "%s", date);
    n->poids_brut = poids_brut;
    n->poids_net = 0.0f;
    n->poids_refus = 0.0f;
    n->statut = 0;

    if (!teteApports) {
        teteApports = n;
    } else {
        Apport *curr = teteApports;
        while (curr->suivant) curr = curr->suivant;
        curr->suivant = n;
    }

    char log_msg[140];
    snprintf(log_msg, sizeof log_msg, "RECEPTION APPORT (Agent: %s)", operateur);
    empiler_action(n, log_msg);
    if (msg) snprintf(msg, msg_len, "Apport #%d (%.2f kg) enregistre par %s.", id, poids_brut, operateur);
    return n;
}

int trier_apport(int id, float taux_impurete, const char *agent_tri, char *msg, int msg_len) {
    Apport *a = rechercher_apport(id);
    if (!a) {
        if (msg) snprintf(msg, msg_len, "Erreur : apport ID %d introuvable.", id);
        return 0;
    }
    if (a->statut != 0) {
        if (msg) snprintf(msg, msg_len, "Erreur : l'apport ID %d a deja ete trie ou traite.", id);
        return 0;
    }
    if (taux_impurete < 0.0f || taux_impurete > 100.0f) {
        if (msg) snprintf(msg, msg_len, "Erreur : taux d'impurete invalide (0 a 100%%).");
        return 0;
    }

    a->poids_refus = a->poids_brut * (taux_impurete / 100.0f);
    a->poids_net = a->poids_brut - a->poids_refus;

    if (a->poids_net <= 0.001f) {
        a->poids_net = 0.0f;
        a->statut = 3;
        char log_rej[140];
        snprintf(log_rej, sizeof log_rej, "LOT REJETE 100%% IMPURETES (Tri: %s)", agent_tri);
        empiler_action(a, log_rej);
        if (msg) snprintf(msg, msg_len, "Lot #%d rejete par %s (100%% impuretes, 0 kg valorisable).", a->id, agent_tri);
        return 1;
    }

    a->statut = 1;
    enfiler_lot(a);
    char log_msg[140];
    snprintf(log_msg, sizeof log_msg, "TRI EFFECTUE (Operateur: %s)", agent_tri);
    empiler_action(a, log_msg);
    if (msg) {
        snprintf(msg, msg_len, "Lot #%d trie par %s : %.2f kg nets (%.2f kg refus) -> place en file FIFO.",
                 a->id, agent_tri, a->poids_net, a->poids_refus);
    }
    return 1;
}

int supprimer_apport(int id, char *msg, int msg_len) {
    Apport *prev = NULL, *curr = teteApports;
    while (curr) {
        if (curr->id == id) {
            retirer_de_la_file(curr);
            retirer_de_la_pile(curr);
            if (prev) prev->suivant = curr->suivant;
            else teteApports = curr->suivant;
            free(curr);
            if (msg) snprintf(msg, msg_len, "Apport #%d supprime de la liste chainee.", id);
            return 1;
        }
        prev = curr;
        curr = curr->suivant;
    }
    if (msg) snprintf(msg, msg_len, "Apport #%d introuvable.", id);
    return 0;
}

const char *libelle_statut_apport(int statut) {
    switch (statut) {
        case 0: return "Recu (A trier)";
        case 1: return "Trie (En file)";
        case 2: return "Valorise";
        case 3: return "Rejete";
        default: return "Inconnu";
    }
}

void liberer_apports(void) {
    Apport *curr = teteApports;
    while (curr) {
        Apport *tmp = curr->suivant;
        free(curr);
        curr = tmp;
    }
    teteApports = NULL;
}
