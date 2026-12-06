#include "stats.h"
#include "apport.h"
#include "type_dechet.h"
#include "NoeudABR.h"

StatsGlobales calculer_statistiques_globales(void) {
    StatsGlobales st = {0};

    for (Apport *a = teteApports; a; a = a->suivant) {
        st.total_lots++;
        st.poids_brut_total += a->poids_brut;
        st.poids_refus_total += a->poids_refus;

        if (a->statut == 0) st.nb_recus++;
        else if (a->statut == 1) st.nb_en_file++;
        else if (a->statut == 2) {
            st.nb_valorises++;
            st.poids_net_valorise += a->poids_net;
            int idx = idx_type_dechet(a->id_type);
            if (idx >= 0) {
                st.valeur_economique_dt += a->poids_net * catalogue[idx].prix_valorisation;
            }
        } else if (a->statut == 3) {
            st.nb_rejetes++;
        }
    }

    for (int i = 0; i < nb_types; i++) {
        if (taux_remplissage_bac(i) >= 80.0f) st.nb_alertes_bacs++;
    }

    st.taux_valorisation = (st.poids_brut_total > 0.0f)
                               ? (st.poids_net_valorise / st.poids_brut_total) * 100.0f
                               : 0.0f;
    return st;
}
