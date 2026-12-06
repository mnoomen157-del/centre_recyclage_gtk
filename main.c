/* ============================================================================
 *  PROJET : Gestion d'un Centre de Recyclage Intelligent — Edition GTK+ 3
 *  EQUIPE : Mahmoud, Wadie, Taha
 * ============================================================================ */

#include "type_dechet.h"
#include "NoeudABR.h"
#include "apport.h"
#include "file.h"
#include "pile.h"
#include "gui.h"
#include <stddef.h>

static void charger_donnees_demo(void) {
    initialiser_catalogue_defaut();

    /* Collectes initiales enregistrees par l'equipe */
    creer_apport(1, 101, "Collecte Tunis Nord",  "Mahmoud", "01/12/2026", 450.0f, NULL, 0);
    creer_apport(2, 102, "Zone Ind. Charguia",  "Wadie",   "02/12/2026", 320.0f, NULL, 0);
    creer_apport(3, 104, "Atelier Metallurgie", "Taha",    "02/12/2026", 180.0f, NULL, 0);
    creer_apport(4, 103, "Eco-Point La Marsa",  "Taha",    "03/12/2026", 260.0f, NULL, 0);

    /* Tri par Wadie et Valorisation par Mahmoud */
    trier_apport(1, 8.0f, "Wadie", NULL, 0);
    traiter_prochain_lot("Mahmoud", NULL, NULL, 0); /* Plastique PET : 414 / 500 kg -> 82.8% (Alerte) */
    trier_apport(2, 12.0f, "Wadie", NULL, 0);       /* Reste en file FIFO */
}

int main(int argc, char **argv) {
    charger_donnees_demo();
    lancer_interface_gtk(argc, argv);

    /* Liberation propre de toute la memoire dynamique */
    liberer_file();
    liberer_pile();
    liberer_apports();
    libererABR(racineABR);
    return 0;
}
