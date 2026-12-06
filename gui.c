/* ============================================================================
 *  INTERFACE GRAPHIQUE GTK+ 3 — ECO-RECYCLAGE INTELLIGENT
 *  Equipe : Mahmoud, Wadie, Taha
 * ============================================================================ */

#include "gui.h"
#include "gui_style.h"
#include "type_dechet.h"
#include "NoeudABR.h"
#include "apport.h"
#include "file.h"
#include "pile.h"
#include "stats.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    GtkWidget *window;
    GtkWidget *lbl_status;

    /* KPI Labels */
    GtkWidget *kpi_brut;
    GtkWidget *kpi_valorise;
    GtkWidget *kpi_taux;
    GtkWidget *kpi_revenu;
    GtkWidget *kpi_alertes;

    /* Tab 1: Catalogue & ABR */
    GtkListStore *store_types;
    GtkWidget *tree_types;
    GtkWidget *ent_type_id;
    GtkWidget *ent_type_nom;
    GtkWidget *combo_type_cat;
    GtkWidget *spin_type_cap;
    GtkWidget *spin_type_prix;
    GtkWidget *ent_abr_search_id;
    GtkWidget *lbl_abr_result;
    GtkWidget *combo_vidage_bac;

    /* Tab 2: Apports (Liste Chainee) */
    GtkListStore *store_apports;
    GtkWidget *tree_apports;
    GtkWidget *ent_app_id;
    GtkWidget *combo_app_type;
    GtkWidget *ent_app_source;
    GtkWidget *combo_app_agent;
    GtkWidget *ent_app_date;
    GtkWidget *spin_app_poids;

    /* Tab 3: Tri & File FIFO */
    GtkWidget *combo_tri_apport;
    GtkWidget *spin_tri_impurete;
    GtkWidget *combo_tri_agent;
    GtkListStore *store_file;
    GtkWidget *combo_val_superviseur;

    /* Tab 4: Pile LIFO & Undo */
    GtkListStore *store_pile;

    /* Tab 5: Statistiques Globales */
    GtkWidget *prog_global_val;
    GtkWidget *lbl_stats_details;
    GtkListStore *store_stats_bacs;
} AppWidgets;

static AppWidgets app;

static void notifier_statut(const char *message, gboolean alerte) {
    gtk_label_set_text(GTK_LABEL(app.lbl_status), message);
    GtkStyleContext *ctx = gtk_widget_get_style_context(app.lbl_status);
    gtk_style_context_remove_class(ctx, "status-bar-ok");
    gtk_style_context_remove_class(ctx, "status-bar-warn");
    gtk_style_context_add_class(ctx, alerte ? "status-bar-warn" : "status-bar-ok");
}

static GtkWidget *creer_combo_equipe(int index_defaut) {
    GtkWidget *combo = gtk_combo_box_text_new();
    const char *membres[] = {"Mahmoud", "Wadie", "Taha"};
    for (int i = 0; i < 3; i++) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), membres[i]);
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo), index_defaut);
    return combo;
}

static void rafraichir_toute_interface(void) {
    char buf[256];
    GtkTreeIter iter;

    /* 1. KPIs & Statistiques Globales */
    StatsGlobales st = calculer_statistiques_globales();
    g_snprintf(buf, sizeof buf, "%.1f kg", st.poids_brut_total);
    gtk_label_set_text(GTK_LABEL(app.kpi_brut), buf);

    g_snprintf(buf, sizeof buf, "%.1f kg", st.poids_net_valorise);
    gtk_label_set_text(GTK_LABEL(app.kpi_valorise), buf);

    g_snprintf(buf, sizeof buf, "%.1f %%", st.taux_valorisation);
    gtk_label_set_text(GTK_LABEL(app.kpi_taux), buf);

    g_snprintf(buf, sizeof buf, "%.2f DT", st.valeur_economique_dt);
    gtk_label_set_text(GTK_LABEL(app.kpi_revenu), buf);

    g_snprintf(buf, sizeof buf, "%d bac(s) >= 80%%", st.nb_alertes_bacs);
    gtk_label_set_text(GTK_LABEL(app.kpi_alertes), buf);

    /* 2. Catalogue & Bacs (Tableau + ABR) */
    gtk_list_store_clear(app.store_types);
    gtk_list_store_clear(app.store_stats_bacs);
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(app.combo_app_type));
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(app.combo_vidage_bac));

    for (int i = 0; i < nb_types; i++) {
        float taux = taux_remplissage_bac(i);
        int prog = (int)(taux > 100.0f ? 100.0f : taux);
        char stock_str[64], prix_str[32], taux_str[32], rev_str[32], item_combo[96];

        g_snprintf(stock_str, sizeof stock_str, "%.1f / %.1f kg", catalogue[i].stock_actuel, catalogue[i].capacite_max);
        g_snprintf(prix_str, sizeof prix_str, "%.2f DT/kg", catalogue[i].prix_valorisation);
        g_snprintf(taux_str, sizeof taux_str, "%.1f %%", taux);
        g_snprintf(rev_str, sizeof rev_str, "%.2f DT", catalogue[i].stock_actuel * catalogue[i].prix_valorisation);

        const char *etat_lbl = (catalogue[i].etat == 1) ? "ALERTE >= 80%" : "Optimal";
        const char *couleur_ligne = (catalogue[i].etat == 1) ? "#fee2e2" : "#ffffff";

        gtk_list_store_append(app.store_types, &iter);
        gtk_list_store_set(app.store_types, &iter,
                           0, catalogue[i].id,
                           1, catalogue[i].nom,
                           2, catalogue[i].categorie,
                           3, stock_str,
                           4, prog,
                           5, prix_str,
                           6, etat_lbl,
                           7, couleur_ligne,
                           -1);

        gtk_list_store_append(app.store_stats_bacs, &iter);
        gtk_list_store_set(app.store_stats_bacs, &iter,
                           0, catalogue[i].id,
                           1, catalogue[i].nom,
                           2, catalogue[i].categorie,
                           3, stock_str,
                           4, taux_str,
                           5, rev_str,
                           -1);

        g_snprintf(item_combo, sizeof item_combo, "%d - %s", catalogue[i].id, catalogue[i].nom);
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.combo_app_type), item_combo);
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.combo_vidage_bac), item_combo);
    }
    if (nb_types > 0) {
        gtk_combo_box_set_active(GTK_COMBO_BOX(app.combo_app_type), 0);
        gtk_combo_box_set_active(GTK_COMBO_BOX(app.combo_vidage_bac), 0);
    }

    /* 3. Liste Chainee des Apports */
    gtk_list_store_clear(app.store_apports);
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(app.combo_tri_apport));
    int count_a_trier = 0;

    for (Apport *a = teteApports; a; a = a->suivant) {
        int idx = idx_type_dechet(a->id_type);
        const char *nom_type = (idx >= 0) ? catalogue[idx].nom : "Inconnu";
        char brut_s[32], net_s[32];
        g_snprintf(brut_s, sizeof brut_s, "%.2f kg", a->poids_brut);
        g_snprintf(net_s, sizeof net_s, "%.2f kg", a->poids_net);

        const char *bg = "#ffffff";
        if (a->statut == 0) bg = "#fef3c7";
        else if (a->statut == 1) bg = "#ccfbf1";
        else if (a->statut == 2) bg = "#dcfce7";
        else if (a->statut == 3) bg = "#fee2e2";

        gtk_list_store_append(app.store_apports, &iter);
        gtk_list_store_set(app.store_apports, &iter,
                           0, a->id,
                           1, nom_type,
                           2, a->source,
                           3, a->operateur,
                           4, a->date,
                           5, brut_s,
                           6, net_s,
                           7, libelle_statut_apport(a->statut),
                           8, bg,
                           -1);

        if (a->statut == 0) {
            char tri_item[128];
            g_snprintf(tri_item, sizeof tri_item, "Lot #%d | %s (%.1f kg - %s)",
                       a->id, nom_type, a->poids_brut, a->operateur);
            gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.combo_tri_apport), tri_item);
            count_a_trier++;
        }
    }
    if (count_a_trier > 0) {
        gtk_combo_box_set_active(GTK_COMBO_BOX(app.combo_tri_apport), 0);
    }

    /* 4. File FIFO */
    gtk_list_store_clear(app.store_file);
    int pos = 1;
    for (NoeudFile *f = teteFile; f; f = f->suivant) {
        int idx = idx_type_dechet(f->lot->id_type);
        const char *nom_type = (idx >= 0) ? catalogue[idx].nom : "Inconnu";
        char net_s[32];
        g_snprintf(net_s, sizeof net_s, "%.2f kg", f->lot->poids_net);

        gtk_list_store_append(app.store_file, &iter);
        gtk_list_store_set(app.store_file, &iter,
                           0, pos++,
                           1, f->lot->id,
                           2, nom_type,
                           3, net_s,
                           4, f->lot->operateur,
                           5, f->lot->source,
                           -1);
    }

    /* 5. Pile LIFO (Journal d'audit) */
    gtk_list_store_clear(app.store_pile);
    int rang = 1;
    for (NoeudPile *p = sommetPile; p; p = p->suivant) {
        char pos_s[24];
        g_snprintf(pos_s, sizeof pos_s, (rang == 1) ? "#1 [SOMMET]" : "#%d", rang);
        rang++;

        gtk_list_store_append(app.store_pile, &iter);
        gtk_list_store_set(app.store_pile, &iter,
                           0, pos_s,
                           1, p->lot ? p->lot->id : -1,
                           2, p->action,
                           3, p->lot ? p->lot->source : "N/A",
                           -1);
    }

    /* 6. Onglet Statistiques */
    double frac = st.taux_valorisation / 100.0;
    if (frac < 0.0) frac = 0.0;
    if (frac > 1.0) frac = 1.0;
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(app.prog_global_val), frac);
    g_snprintf(buf, sizeof buf, "Taux Global de Valorisation : %.2f %%", st.taux_valorisation);
    gtk_progress_bar_set_text(GTK_PROGRESS_BAR(app.prog_global_val), buf);

    char resume[512];
    g_snprintf(resume, sizeof resume,
               "Lots enregistres : %d   |   A trier : %d   |   En file FIFO : %d   |   Valorises : %d   |   Rejetes : %d\n"
               "Poids brut collecte : %.2f kg   |   Matiere nette valorisee : %.2f kg   |   Refus de tri : %.2f kg\n"
               "Valeur economique cumulee des stocks valorises : %.2f DT",
               st.total_lots, st.nb_recus, st.nb_en_file, st.nb_valorises, st.nb_rejetes,
               st.poids_brut_total, st.poids_net_valorise, st.poids_refus_total,
               st.valeur_economique_dt);
    gtk_label_set_text(GTK_LABEL(app.lbl_stats_details), resume);
}

/* --- Callbacks --- */

static void on_ajouter_type_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn; (void)user_data;
    const char *id_txt = gtk_entry_get_text(GTK_ENTRY(app.ent_type_id));
    const char *nom = gtk_entry_get_text(GTK_ENTRY(app.ent_type_nom));
    gchar *cat = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app.combo_type_cat));
    int id = atoi(id_txt);
    float cap = (float)gtk_spin_button_get_value(GTK_SPIN_BUTTON(app.spin_type_cap));
    float prix = (float)gtk_spin_button_get_value(GTK_SPIN_BUTTON(app.spin_type_prix));

    char msg[200];
    if (strlen(nom) == 0) {
        notifier_statut("Erreur : veuillez saisir le nom du materiau.", TRUE);
        g_free(cat);
        return;
    }
    int ok = ajouter_type_dechet(id, nom, cat ? cat : "Recyclable", cap, prix, msg, sizeof msg);
    g_free(cat);
    notifier_statut(msg, !ok);
    if (ok) {
        gtk_entry_set_text(GTK_ENTRY(app.ent_type_id), "");
        gtk_entry_set_text(GTK_ENTRY(app.ent_type_nom), "");
        rafraichir_toute_interface();
    }
}

static void on_rechercher_abr_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn; (void)user_data;
    int id = atoi(gtk_entry_get_text(GTK_ENTRY(app.ent_abr_search_id)));
    int etapes = 0;
    NoeudABR *res = rechercherABR(racineABR, id, &etapes);
    char msg[256];
    if (res) {
        int i = res->index;
        g_snprintf(msg, sizeof msg,
                   "Trouve en %d comparaison(s) ABR : %s (%s) — Stock : %.1f / %.1f kg (%.1f%%)",
                   etapes, catalogue[i].nom, catalogue[i].categorie,
                   catalogue[i].stock_actuel, catalogue[i].capacite_max, taux_remplissage_bac(i));
        gtk_label_set_text(GTK_LABEL(app.lbl_abr_result), msg);
        notifier_statut(msg, FALSE);
    } else {
        g_snprintf(msg, sizeof msg, "ID %d introuvable dans l'ABR (%d comparaison(s)).", id, etapes);
        gtk_label_set_text(GTK_LABEL(app.lbl_abr_result), msg);
        notifier_statut(msg, TRUE);
    }
}

static void on_afficher_abr_infixe_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn; (void)user_data;
    char texte[2048] = "Parcours Infixe de l'Arbre Binaire de Recherche (trie par ID) :\n\n";
    parcours_ABR_infixe_texte(racineABR, texte, sizeof texte);

    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(app.window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_INFO,
        GTK_BUTTONS_CLOSE,
        "%s", texte
    );
    gtk_window_set_title(GTK_WINDOW(dialog), "Structure ABR — Indexation du Catalogue");
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

static void on_vider_bac_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn; (void)user_data;
    gchar *sel = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app.combo_vidage_bac));
    if (!sel) return;
    int id = atoi(sel);
    g_free(sel);

    char msg[256];
    float poids = 0.0f, rev = 0.0f;
    int ok = vider_bac_type_dechet(id, &poids, &rev, msg, sizeof msg);
    notifier_statut(msg, !ok);
    rafraichir_toute_interface();
}

static void on_creer_apport_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn; (void)user_data;
    int id = atoi(gtk_entry_get_text(GTK_ENTRY(app.ent_app_id)));
    gchar *type_str = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app.combo_app_type));
    const char *source = gtk_entry_get_text(GTK_ENTRY(app.ent_app_source));
    gchar *agent = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app.combo_app_agent));
    const char *date = gtk_entry_get_text(GTK_ENTRY(app.ent_app_date));
    float poids = (float)gtk_spin_button_get_value(GTK_SPIN_BUTTON(app.spin_app_poids));

    if (!type_str || strlen(source) == 0 || strlen(date) == 0) {
        notifier_statut("Erreur : veuillez remplir tous les champs de l'apport.", TRUE);
        g_free(type_str);
        g_free(agent);
        return;
    }

    int id_type = atoi(type_str);
    char msg[200];
    Apport *a = creer_apport(id, id_type, source, agent ? agent : "Mahmoud", date, poids, msg, sizeof msg);
    g_free(type_str);
    g_free(agent);

    notifier_statut(msg, a == NULL);
    if (a) {
        gtk_entry_set_text(GTK_ENTRY(app.ent_app_id), "");
        gtk_entry_set_text(GTK_ENTRY(app.ent_app_source), "");
        rafraichir_toute_interface();
    }
}

static void on_supprimer_apport_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn; (void)user_data;
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(app.tree_apports));
    GtkTreeIter iter;
    GtkTreeModel *model;
    if (!gtk_tree_selection_get_selected(sel, &model, &iter)) {
        notifier_statut("Veuillez selectionner un apport dans la liste avant de supprimer.", TRUE);
        return;
    }
    int id = 0;
    gtk_tree_model_get(model, &iter, 0, &id, -1);
    char msg[160];
    int ok = supprimer_apport(id, msg, sizeof msg);
    notifier_statut(msg, !ok);
    rafraichir_toute_interface();
}

static void on_trier_apport_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn; (void)user_data;
    gchar *sel = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app.combo_tri_apport));
    if (!sel) {
        notifier_statut("Aucun lot en attente de tri dans la liste.", TRUE);
        return;
    }
    int id = 0;
    sscanf(sel, "Lot #%d", &id);
    g_free(sel);

    float taux = (float)gtk_spin_button_get_value(GTK_SPIN_BUTTON(app.spin_tri_impurete));
    gchar *agent = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app.combo_tri_agent));

    char msg[240];
    int ok = trier_apport(id, taux, agent ? agent : "Wadie", msg, sizeof msg);
    g_free(agent);
    notifier_statut(msg, !ok);
    rafraichir_toute_interface();
}

static void on_traiter_fifo_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn; (void)user_data;
    gchar *sup = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app.combo_val_superviseur));
    char msg[256];
    int alerte = 0;
    int ok = traiter_prochain_lot(sup ? sup : "Mahmoud", &alerte, msg, sizeof msg);
    g_free(sup);
    notifier_statut(msg, !ok || alerte);
    rafraichir_toute_interface();
}

static void on_undo_pile_clicked(GtkButton *btn, gpointer user_data) {
    (void)btn; (void)user_data;
    char msg[256];
    int ok = depiler_et_annuler_derniere_action(msg, sizeof msg);
    notifier_statut(msg, !ok);
    rafraichir_toute_interface();
}

/* --- Construction des 5 Onglets --- */

static GtkWidget *construire_onglet_catalogue(void) {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);

    app.store_types = gtk_list_store_new(8,
        G_TYPE_INT, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_INT, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    app.tree_types = gtk_tree_view_new_with_model(GTK_TREE_MODEL(app.store_types));

    const char *titres[] = {"ID", "Materiau", "Filiere", "Stock / Capacite", "Remplissage", "Tarif", "Etat Bac"};
    for (int i = 0; i < 7; i++) {
        GtkTreeViewColumn *col;
        if (i == 4) {
            GtkCellRenderer *prog = gtk_cell_renderer_progress_new();
            col = gtk_tree_view_column_new_with_attributes(titres[i], prog, "value", 4, NULL);
        } else {
            GtkCellRenderer *ren = gtk_cell_renderer_text_new();
            col = gtk_tree_view_column_new_with_attributes(titres[i], ren, "text", i, "cell-background", 7, NULL);
        }
        gtk_tree_view_column_set_resizable(col, TRUE);
        gtk_tree_view_append_column(GTK_TREE_VIEW(app.tree_types), col);
    }

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_size_request(scroll, -1, 210);
    gtk_container_add(GTK_CONTAINER(scroll), app.tree_types);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);

    GtkWidget *hbox_bottom = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);

    GtkWidget *card_add = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_style_context_add_class(gtk_widget_get_style_context(card_add), "panel-card");
    GtkWidget *lbl_add = gtk_label_new("Ajouter un Type de Dechet (Tableau + Indexation ABR)");
    gtk_widget_set_halign(lbl_add, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl_add), "section-title");
    gtk_box_pack_start(GTK_BOX(card_add), lbl_add, FALSE, FALSE, 0);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 6);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);

    app.ent_type_id = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app.ent_type_id), "ex: 106");
    app.ent_type_nom = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app.ent_type_nom), "ex: Dechets Electroniques");

    app.combo_type_cat = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.combo_type_cat), "Recyclable");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.combo_type_cat), "Valorisable");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.combo_type_cat), "Compostage");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.combo_type_cat), "Special DEEE");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app.combo_type_cat), 0);

    app.spin_type_cap = gtk_spin_button_new_with_range(50.0, 10000.0, 50.0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app.spin_type_cap), 500.0);
    app.spin_type_prix = gtk_spin_button_new_with_range(0.05, 50.0, 0.10);
    gtk_spin_button_set_digits(GTK_SPIN_BUTTON(app.spin_type_prix), 2);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app.spin_type_prix), 1.50);

    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("ID :"), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), app.ent_type_id, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Nom :"), 2, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), app.ent_type_nom, 3, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Filiere :"), 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), app.combo_type_cat, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Cap. Max (kg) :"), 2, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), app.spin_type_cap, 3, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Prix (DT/kg) :"), 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), app.spin_type_prix, 1, 2, 1, 1);

    GtkWidget *btn_add = gtk_button_new_with_label("+ Ajouter au Catalogue");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_add), "btn-eco");
    g_signal_connect(btn_add, "clicked", G_CALLBACK(on_ajouter_type_clicked), NULL);
    gtk_grid_attach(GTK_GRID(grid), btn_add, 2, 2, 2, 1);

    gtk_box_pack_start(GTK_BOX(card_add), grid, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_bottom), card_add, TRUE, TRUE, 0);

    GtkWidget *card_right = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_style_context_add_class(gtk_widget_get_style_context(card_right), "panel-card");

    GtkWidget *lbl_abr = gtk_label_new("Recherche Rapide ABR & Module Comp. 2 (Saturation >= 80%)");
    gtk_widget_set_halign(lbl_abr, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl_abr), "section-title");
    gtk_box_pack_start(GTK_BOX(card_right), lbl_abr, FALSE, FALSE, 0);

    GtkWidget *hbox_abr = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    app.ent_abr_search_id = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app.ent_abr_search_id), "ID (ex: 101)");
    GtkWidget *btn_search = gtk_button_new_with_label("Rechercher ABR");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_search), "btn-teal");
    g_signal_connect(btn_search, "clicked", G_CALLBACK(on_rechercher_abr_clicked), NULL);

    GtkWidget *btn_infix = gtk_button_new_with_label("Voir Arbre Infixe");
    g_signal_connect(btn_infix, "clicked", G_CALLBACK(on_afficher_abr_infixe_clicked), NULL);

    gtk_box_pack_start(GTK_BOX(hbox_abr), app.ent_abr_search_id, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_abr), btn_search, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_abr), btn_infix, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(card_right), hbox_abr, FALSE, FALSE, 0);

    app.lbl_abr_result = gtk_label_new("Complexite ABR : O(log n) comparaisons.");
    gtk_widget_set_halign(app.lbl_abr_result, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(card_right), app.lbl_abr_result, FALSE, FALSE, 0);

    GtkWidget *hbox_vid = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    app.combo_vidage_bac = gtk_combo_box_text_new();
    GtkWidget *btn_vider = gtk_button_new_with_label("Vider / Expedier Bac (Valorisation)");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_vider), "btn-coral");
    g_signal_connect(btn_vider, "clicked", G_CALLBACK(on_vider_bac_clicked), NULL);

    gtk_box_pack_start(GTK_BOX(hbox_vid), app.combo_vidage_bac, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_vid), btn_vider, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(card_right), hbox_vid, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(hbox_bottom), card_right, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), hbox_bottom, FALSE, FALSE, 0);

    return vbox;
}

static GtkWidget *construire_onglet_apports(void) {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);

    app.store_apports = gtk_list_store_new(9,
        G_TYPE_INT, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    app.tree_apports = gtk_tree_view_new_with_model(GTK_TREE_MODEL(app.store_apports));

    const char *titres[] = {"ID", "Type Dechet", "Point de Collecte", "Agent", "Date", "Poids Brut", "Poids Net", "Statut"};
    for (int i = 0; i < 8; i++) {
        GtkCellRenderer *ren = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *col = gtk_tree_view_column_new_with_attributes(titres[i], ren, "text", i, "cell-background", 8, NULL);
        gtk_tree_view_column_set_resizable(col, TRUE);
        gtk_tree_view_append_column(GTK_TREE_VIEW(app.tree_apports), col);
    }

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_size_request(scroll, -1, 220);
    gtk_container_add(GTK_CONTAINER(scroll), app.tree_apports);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);

    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_style_context_add_class(gtk_widget_get_style_context(card), "panel-card");

    GtkWidget *lbl = gtk_label_new("Enregistrer une Nouvelle Collecte (Insertion dans la Liste Chainee)");
    gtk_widget_set_halign(lbl, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl), "section-title");
    gtk_box_pack_start(GTK_BOX(card), lbl, FALSE, FALSE, 0);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 6);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);

    app.ent_app_id = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app.ent_app_id), "ex: 5");
    app.combo_app_type = gtk_combo_box_text_new();
    app.ent_app_source = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app.ent_app_source), "ex: Campus Universitaire Manouba");
    app.combo_app_agent = creer_combo_equipe(0);
    app.ent_app_date = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(app.ent_app_date), "03/12/2026");
    app.spin_app_poids = gtk_spin_button_new_with_range(1.0, 5000.0, 10.0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app.spin_app_poids), 150.0);

    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("ID Lot :"), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), app.ent_app_id, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Materiau :"), 2, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), app.combo_app_type, 3, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Agent Collecte :"), 4, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), app.combo_app_agent, 5, 0, 1, 1);

    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Source :"), 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), app.ent_app_source, 1, 1, 2, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Date :"), 3, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), app.ent_app_date, 4, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Poids Brut (kg) :"), 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), app.spin_app_poids, 1, 2, 1, 1);

    GtkWidget *btn_add = gtk_button_new_with_label("+ Enregistrer l'Apport");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_add), "btn-eco");
    g_signal_connect(btn_add, "clicked", G_CALLBACK(on_creer_apport_clicked), NULL);
    gtk_grid_attach(GTK_GRID(grid), btn_add, 2, 2, 2, 1);

    GtkWidget *btn_del = gtk_button_new_with_label("Supprimer la Selection");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_del), "btn-coral");
    g_signal_connect(btn_del, "clicked", G_CALLBACK(on_supprimer_apport_clicked), NULL);
    gtk_grid_attach(GTK_GRID(grid), btn_del, 4, 2, 2, 1);

    gtk_box_pack_start(GTK_BOX(card), grid, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), card, FALSE, FALSE, 0);

    return vbox;
}

static GtkWidget *construire_onglet_tri_fifo(void) {
    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(hbox), 10);

    GtkWidget *card_tri = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_style_context_add_class(gtk_widget_get_style_context(card_tri), "panel-card");

    GtkWidget *lbl_tri = gtk_label_new("1. Poste de Tri & Controle Qualite (Liste -> File FIFO)");
    gtk_widget_set_halign(lbl_tri, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl_tri), "section-title");
    gtk_box_pack_start(GTK_BOX(card_tri), lbl_tri, FALSE, FALSE, 0);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);

    app.combo_tri_apport = gtk_combo_box_text_new();
    app.spin_tri_impurete = gtk_spin_button_new_with_range(0.0, 100.0, 1.0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app.spin_tri_impurete), 10.0);
    app.combo_tri_agent = creer_combo_equipe(1);

    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Lot recu a trier :"), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), app.combo_tri_apport, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Taux d'impurete (%) :"), 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), app.spin_tri_impurete, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Operateur de tri :"), 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), app.combo_tri_agent, 1, 2, 1, 1);

    gtk_box_pack_start(GTK_BOX(card_tri), grid, FALSE, FALSE, 0);

    GtkWidget *btn_trier = gtk_button_new_with_label("Valider le Tri & Enfiler en FIFO");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_trier), "btn-teal");
    g_signal_connect(btn_trier, "clicked", G_CALLBACK(on_trier_apport_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(card_tri), btn_trier, FALSE, FALSE, 4);

    gtk_box_pack_start(GTK_BOX(hbox), card_tri, FALSE, FALSE, 0);

    GtkWidget *card_fifo = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(card_fifo), "panel-card");

    GtkWidget *lbl_fifo = gtk_label_new("2. File FIFO des Lots Prets pour Valorisation");
    gtk_widget_set_halign(lbl_fifo, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl_fifo), "section-title");
    gtk_box_pack_start(GTK_BOX(card_fifo), lbl_fifo, FALSE, FALSE, 0);

    app.store_file = gtk_list_store_new(6, G_TYPE_INT, G_TYPE_INT, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    GtkWidget *tree_file = gtk_tree_view_new_with_model(GTK_TREE_MODEL(app.store_file));

    const char *titres[] = {"Position FIFO", "ID Lot", "Materiau", "Poids Net", "Collecteur", "Source"};
    for (int i = 0; i < 6; i++) {
        GtkCellRenderer *ren = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *col = gtk_tree_view_column_new_with_attributes(titres[i], ren, "text", i, NULL);
        gtk_tree_view_column_set_resizable(col, TRUE);
        gtk_tree_view_append_column(GTK_TREE_VIEW(tree_file), col);
    }

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scroll), tree_file);
    gtk_box_pack_start(GTK_BOX(card_fifo), scroll, TRUE, TRUE, 0);

    GtkWidget *hbox_val = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(hbox_val), gtk_label_new("Superviseur Valorisation :"), FALSE, FALSE, 0);
    app.combo_val_superviseur = creer_combo_equipe(0);
    gtk_box_pack_start(GTK_BOX(hbox_val), app.combo_val_superviseur, FALSE, FALSE, 0);

    GtkWidget *btn_val = gtk_button_new_with_label("Traiter & Valoriser le Prochain Lot (Tete FIFO)");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_val), "btn-eco");
    g_signal_connect(btn_val, "clicked", G_CALLBACK(on_traiter_fifo_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(hbox_val), btn_val, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(card_fifo), hbox_val, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), card_fifo, TRUE, TRUE, 0);

    return hbox;
}

static GtkWidget *construire_onglet_pile_audit(void) {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);

    GtkWidget *hbox_top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget *lbl = gtk_label_new("Module Complementaire 1 : Journal d'Audit Chronologique Inverse (Pile LIFO)");
    gtk_widget_set_halign(lbl, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl), "section-title");

    GtkWidget *btn_undo = gtk_button_new_with_label("Annuler la Derniere Operation (Undo LIFO)");
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_undo), "btn-amber");
    g_signal_connect(btn_undo, "clicked", G_CALLBACK(on_undo_pile_clicked), NULL);

    gtk_box_pack_start(GTK_BOX(hbox_top), lbl, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_top), btn_undo, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), hbox_top, FALSE, FALSE, 0);

    app.store_pile = gtk_list_store_new(4, G_TYPE_STRING, G_TYPE_INT, G_TYPE_STRING, G_TYPE_STRING);
    GtkWidget *tree_pile = gtk_tree_view_new_with_model(GTK_TREE_MODEL(app.store_pile));

    const char *titres[] = {"Rang Pile", "ID Lot", "Operation & Responsable", "Point de Collecte"};
    for (int i = 0; i < 4; i++) {
        GtkCellRenderer *ren = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *col = gtk_tree_view_column_new_with_attributes(titres[i], ren, "text", i, NULL);
        gtk_tree_view_column_set_resizable(col, TRUE);
        gtk_tree_view_append_column(GTK_TREE_VIEW(tree_pile), col);
    }

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scroll), tree_pile);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);

    return vbox;
}

static GtkWidget *construire_onglet_stats(void) {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);

    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(card), "panel-card");

    GtkWidget *lbl = gtk_label_new("Bilan Ecologique & Rentabilite par Filiere de Recyclage");
    gtk_widget_set_halign(lbl, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl), "section-title");
    gtk_box_pack_start(GTK_BOX(card), lbl, FALSE, FALSE, 0);

    app.prog_global_val = gtk_progress_bar_new();
    gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(app.prog_global_val), TRUE);
    gtk_box_pack_start(GTK_BOX(card), app.prog_global_val, FALSE, FALSE, 4);

    app.lbl_stats_details = gtk_label_new("");
    gtk_widget_set_halign(app.lbl_stats_details, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(card), app.lbl_stats_details, FALSE, FALSE, 4);

    gtk_box_pack_start(GTK_BOX(vbox), card, FALSE, FALSE, 0);

    app.store_stats_bacs = gtk_list_store_new(6,
        G_TYPE_INT, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    GtkWidget *tree_stats = gtk_tree_view_new_with_model(GTK_TREE_MODEL(app.store_stats_bacs));

    const char *titres[] = {"ID", "Materiau", "Filiere", "Stock / Capacite", "Taux Occupation", "Valeur Stock (DT)"};
    for (int i = 0; i < 6; i++) {
        GtkCellRenderer *ren = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *col = gtk_tree_view_column_new_with_attributes(titres[i], ren, "text", i, NULL);
        gtk_tree_view_column_set_resizable(col, TRUE);
        gtk_tree_view_append_column(GTK_TREE_VIEW(tree_stats), col);
    }

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scroll), tree_stats);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);

    return vbox;
}

void lancer_interface_gtk(int argc, char **argv) {
    gtk_init(&argc, &argv);
    appliquer_theme_eco_gtk();

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_default_size(GTK_WINDOW(app.window), 1120, 680);
    gtk_window_set_position(GTK_WINDOW(app.window), GTK_WIN_POS_CENTER);
    g_signal_connect(app.window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *header = gtk_header_bar_new();
    gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(header), TRUE);
    gtk_header_bar_set_title(GTK_HEADER_BAR(header), "Eco-Recyclage Intelligent — Centre de Tri & Valorisation");
    gtk_header_bar_set_subtitle(GTK_HEADER_BAR(header), "Equipe : Mahmoud • Wadie • Taha");
    gtk_window_set_titlebar(GTK_WINDOW(app.window), header);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(root), 12);
    gtk_container_add(GTK_CONTAINER(app.window), root);

    GtkWidget *banner = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_style_context_add_class(gtk_widget_get_style_context(banner), "eco-banner");
    GtkWidget *banner_left = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    GtkWidget *b_title = gtk_label_new("PLATEFORME DE PILOTAGE DU CENTRE DE RECYCLAGE INTELLIGENT");
    gtk_widget_set_halign(b_title, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(b_title), "eco-banner-title");
    GtkWidget *b_sub = gtk_label_new("Structures actives : Arbre Binaire (ABR) • Liste Chainee • File FIFO • Pile LIFO (Audit & Undo)");
    gtk_widget_set_halign(b_sub, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(b_sub), "eco-banner-sub");
    gtk_box_pack_start(GTK_BOX(banner_left), b_title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(banner_left), b_sub, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(banner), banner_left, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(root), banner, FALSE, FALSE, 0);

    GtkWidget *kpi_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_set_homogeneous(GTK_BOX(kpi_row), TRUE);
    gtk_box_pack_start(GTK_BOX(kpi_row), creer_carte_kpi("POIDS COLLECTE", "[Collecte]", "", &app.kpi_brut), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(kpi_row), creer_carte_kpi("MATIERE VALORISEE", "[Recyclage]", "kpi-card-teal", &app.kpi_valorise), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(kpi_row), creer_carte_kpi("TAUX VALORISATION", "[Rendement]", "", &app.kpi_taux), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(kpi_row), creer_carte_kpi("REVENU GENERE", "[Valeur DT]", "kpi-card-amber", &app.kpi_revenu), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(kpi_row), creer_carte_kpi("BACS EN ALERTE", "[Seuil >=80%]", "kpi-card-coral", &app.kpi_alertes), TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(root), kpi_row, FALSE, FALSE, 0);

    GtkWidget *notebook = gtk_notebook_new();
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), construire_onglet_catalogue(), gtk_label_new("1. Catalogue & Bacs [Tableau + ABR]"));
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), construire_onglet_apports(),   gtk_label_new("2. Apports & Collectes [Liste Chainee]"));
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), construire_onglet_tri_fifo(),  gtk_label_new("3. Tri & Traitement [File FIFO]"));
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), construire_onglet_pile_audit(),gtk_label_new("4. Journal & Undo [Pile LIFO]"));
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), construire_onglet_stats(),     gtk_label_new("5. Statistiques & Bilan"));
    gtk_box_pack_start(GTK_BOX(root), notebook, TRUE, TRUE, 0);

    app.lbl_status = gtk_label_new("Systeme initialise.");
    gtk_widget_set_halign(app.lbl_status, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root), app.lbl_status, FALSE, FALSE, 0);

    rafraichir_toute_interface();
    notifier_statut("Alerte active : le bac 'Plastique PET' (ID 101) est rempli a 82.8% suite a la valorisation du Lot #1 par Mahmoud.", TRUE);

    gtk_widget_show_all(app.window);
    gtk_main();
}
