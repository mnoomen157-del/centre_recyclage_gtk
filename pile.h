#ifndef PILE_H
#define PILE_H

#include "apport.h"

typedef struct NoeudPile {
    Apport *lot;
    char action[140];
    struct NoeudPile *suivant;
} NoeudPile;

extern NoeudPile *sommetPile;

void empiler_ou_maj_pile(Apport *lot, const char *action);
void empiler_action(Apport *lot, const char *action);
void retirer_de_la_pile(Apport *lot);
int depiler_et_annuler_derniere_action(char *msg, int msg_len);
void liberer_pile(void);

#endif
