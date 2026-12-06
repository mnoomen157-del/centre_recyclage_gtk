#include "type_dechet.h"
#include "NoeudABR.h"
#include <stdio.h>
#include <stdlib.h>

TypeDechet catalogue[MAX_TYPES];
int nb_types = 0;

float taux_remplissage_bac(int idx) {
    if (idx < 0 || idx >= nb_types || catalogue[idx].capacite_max <= 0.0f) return 0.0f;
    return (catalogue[idx].stock_actuel / catalogue[idx].capacite_max) * 100.0f;
}

int verifier_alerte_saturation(int idx) {
    if (idx < 0 || idx >= nb_types) return 0;
    float taux = taux_remplissage_bac(idx);
    if (taux >= 80.0f) {
        catalogue[idx].etat = 1;
        return 1;
    }
    catalogue[idx].etat = 0;
    return 0;
}

int ajouter_type_dechet(int id, const char *nom, const char *categorie, float capacite_max, float prix_kg, char *msg, int msg_len) {
    if (nb_types >= MAX_TYPES) {
        if (msg) snprintf(msg, msg_len, "Erreur : capacite maximale du catalogue atteinte.");
        return 0;
    }
    if (id <= 0) {
        if (msg) snprintf(msg, msg_len, "Erreur : l'identifiant doit etre strictement positif.");
        return 0;
    }
    if (idx_type_dechet(id) != -1) {
        if (msg) snprintf(msg, msg_len, "Erreur : un type de dechet avec l'ID %d existe deja.", id);
        return 0;
    }
    if (capacite_max <= 0.0f || prix_kg < 0.0f) {
        if (msg) snprintf(msg, msg_len, "Erreur : capacite ou tarif invalide.");
        return 0;
    }

    int idx = nb_types;
    catalogue[idx].id = id;
    snprintf(catalogue[idx].nom, sizeof catalogue[idx].nom, "%s", nom);
    snprintf(catalogue[idx].categorie, sizeof catalogue[idx].categorie, "%s", categorie);
    catalogue[idx].stock_actuel = 0.0f;
    catalogue[idx].capacite_max = capacite_max;
    catalogue[idx].prix_valorisation = prix_kg;
    catalogue[idx].etat = 0;

    racineABR = insererABR(racineABR, id, idx);
    nb_types++;
    if (msg) snprintf(msg, msg_len, "Materiau '%s' (ID %d) ajoute et indexe dans l'ABR.", nom, id);
    return 1;
}

void initialiser_catalogue_defaut(void) {
    ajouter_type_dechet(101, "Plastique PET",      "Recyclable",  500.0f,  1.40f, NULL, 0);
    ajouter_type_dechet(102, "Carton & Papier",    "Recyclable",  800.0f,  0.65f, NULL, 0);
    ajouter_type_dechet(103, "Verre Menager",      "Recyclable",  1000.0f, 0.45f, NULL, 0);
    ajouter_type_dechet(104, "Aluminium & Metaux", "Valorisable", 400.0f,  3.20f, NULL, 0);
    ajouter_type_dechet(105, "Dechets Organiques", "Compostage",  600.0f,  0.30f, NULL, 0);
}

int vider_bac_type_dechet(int id, float *poids_vide, float *revenu_genere, char *msg, int msg_len) {
    int idx = idx_type_dechet(id);
    if (idx < 0) {
        if (msg) snprintf(msg, msg_len, "Erreur : bac ID %d introuvable.", id);
        return 0;
    }
    float stock = catalogue[idx].stock_actuel;
    if (stock <= 0.001f) {
        if (msg) snprintf(msg, msg_len, "Le bac '%s' est deja vide (0.00 kg).", catalogue[idx].nom);
        return 0;
    }
    float revenu = stock * catalogue[idx].prix_valorisation;
    if (poids_vide) *poids_vide = stock;
    if (revenu_genere) *revenu_genere = revenu;

    if (msg) {
        snprintf(msg, msg_len, "Expedition de %.2f kg de '%s' vers filiere partenaire -> Revenu : %.2f DT.",
                 stock, catalogue[idx].nom, revenu);
    }
    catalogue[idx].stock_actuel = 0.0f;
    catalogue[idx].etat = 0;
    return 1;
}
