#ifndef FILE_H
#define FILE_H

#include "apport.h"

typedef struct NoeudFile {
    Apport *lot;
    struct NoeudFile *suivant;
} NoeudFile;

extern NoeudFile *teteFile;
extern NoeudFile *queueFile;

void enfiler_lot(Apport *lot);
Apport *defiler_lot(void);
void retirer_de_la_file(Apport *lot);
int traiter_prochain_lot(const char *superviseur, int *alerte_declenchee, char *msg, int msg_len);
int taille_file_attente(void);
void liberer_file(void);

#endif
