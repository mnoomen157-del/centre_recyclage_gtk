#include "gui_style.h"

static const char *ECO_GTK_CSS =
    "window { background-color: #f2f7f4; font-family: 'Segoe UI', 'Ubuntu', 'Cantarell', sans-serif; color: #163020; }"
    "headerbar { background: linear-gradient(135deg, #14532d 0%, #166534 55%, #0f766e 100%); color: #ffffff; border-bottom: 2px solid #22c55e; padding: 6px 12px; }"
    "headerbar title { color: #ffffff; font-weight: 800; font-size: 15px; }"
    "headerbar subtitle { color: #bbf7d0; font-size: 11px; font-weight: 600; }"

    ".eco-banner { background: linear-gradient(90deg, #064e3b 0%, #065f46 50%, #115e59 100%); border-radius: 10px; padding: 12px 16px; border: 1px solid #34d399; }"
    ".eco-banner-title { color: #ecfdf5; font-size: 16px; font-weight: 800; }"
    ".eco-banner-sub { color: #a7f3d0; font-size: 12px; font-weight: 600; }"

    ".kpi-card { background-color: #ffffff; border-radius: 10px; padding: 10px 14px; border: 1px solid #cde4d6; border-left: 5px solid #16a34a; }"
    ".kpi-card-teal { border-left-color: #0d9488; }"
    ".kpi-card-amber { border-left-color: #d97706; }"
    ".kpi-card-coral { border-left-color: #dc2626; }"
    ".kpi-title { color: #4b6b58; font-size: 11px; font-weight: 700; }"
    ".kpi-value { color: #14532d; font-size: 18px; font-weight: 800; }"
    ".kpi-value-teal { color: #0f766e; font-size: 18px; font-weight: 800; }"
    ".kpi-value-amber { color: #b45309; font-size: 18px; font-weight: 800; }"
    ".kpi-value-coral { color: #b91c1c; font-size: 18px; font-weight: 800; }"

    ".panel-card { background-color: #ffffff; border-radius: 10px; padding: 12px; border: 1px solid #d1e5d9; }"
    ".section-title { color: #14532d; font-size: 14px; font-weight: 800; }"
    ".badge-struct { background-color: #ccfbf1; color: #115e59; border-radius: 6px; padding: 2px 8px; font-size: 11px; font-weight: 700; }"

    "notebook > header { background-color: #e4efe8; border-bottom: 2px solid #86efac; }"
    "notebook > header tab { padding: 8px 14px; font-weight: 700; color: #1e462f; border-radius: 6px 6px 0 0; }"
    "notebook > header tab:checked { background-color: #ffffff; color: #14532d; border-top: 3px solid #16a34a; }"

    "treeview { background-color: #ffffff; color: #163020; font-size: 12px; }"
    "treeview:selected { background-color: #dcfce7; color: #14532d; font-weight: 700; }"
    "treeview header button { background-color: #e8f5ee; color: #14532d; font-weight: 800; border-bottom: 1px solid #bbf7d0; }"

    "button.btn-eco { background: linear-gradient(180deg, #16a34a 0%, #15803d 100%); color: #ffffff; font-weight: 700; border-radius: 7px; padding: 7px 14px; border: none; }"
    "button.btn-eco:hover { background: #166534; }"
    "button.btn-teal { background: linear-gradient(180deg, #0d9488 0%, #0f766e 100%); color: #ffffff; font-weight: 700; border-radius: 7px; padding: 7px 14px; border: none; }"
    "button.btn-teal:hover { background: #115e59; }"
    "button.btn-amber { background: linear-gradient(180deg, #f59e0b 0%, #d97706 100%); color: #ffffff; font-weight: 700; border-radius: 7px; padding: 7px 14px; border: none; }"
    "button.btn-amber:hover { background: #b45309; }"
    "button.btn-coral { background: linear-gradient(180deg, #ef4444 0%, #dc2626 100%); color: #ffffff; font-weight: 700; border-radius: 7px; padding: 7px 14px; border: none; }"
    "button.btn-coral:hover { background: #b91c1c; }"

    ".status-bar-ok { background-color: #dcfce7; color: #14532d; border: 1px solid #86efac; border-radius: 8px; padding: 8px 12px; font-weight: 700; }"
    ".status-bar-warn { background-color: #fee2e2; color: #991b1b; border: 1px solid #fca5a5; border-radius: 8px; padding: 8px 12px; font-weight: 700; }"
    "progressbar trough { min-height: 16px; border-radius: 8px; background-color: #e2e8f0; }"
    "progressbar progress { min-height: 16px; border-radius: 8px; background-color: #16a34a; }";

void appliquer_theme_eco_gtk(void) {
    GtkCssProvider *provider = gtk_css_provider_new();
    gtk_css_provider_load_from_data(provider, ECO_GTK_CSS, -1, NULL);
    GdkScreen *screen = gdk_screen_get_default();
    if (screen) {
        gtk_style_context_add_provider_for_screen(
            screen,
            GTK_STYLE_PROVIDER(provider),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
        );
    }
    g_object_unref(provider);
}

GtkWidget *creer_carte_kpi(const char *titre, const char *icone, const char *classe_css, GtkWidget **out_valeur_label) {
    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 3);
    GtkStyleContext *ctx = gtk_widget_get_style_context(card);
    gtk_style_context_add_class(ctx, "kpi-card");
    if (classe_css && classe_css[0] != '\0') {
        gtk_style_context_add_class(ctx, classe_css);
    }

    char titre_complet[128];
    g_snprintf(titre_complet, sizeof titre_complet, "%s  %s", icone, titre);
    GtkWidget *lbl_t = gtk_label_new(titre_complet);
    gtk_widget_set_halign(lbl_t, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl_t), "kpi-title");

    GtkWidget *lbl_v = gtk_label_new("0");
    gtk_widget_set_halign(lbl_v, GTK_ALIGN_START);
    GtkStyleContext *vctx = gtk_widget_get_style_context(lbl_v);
    if (g_strcmp0(classe_css, "kpi-card-teal") == 0) gtk_style_context_add_class(vctx, "kpi-value-teal");
    else if (g_strcmp0(classe_css, "kpi-card-amber") == 0) gtk_style_context_add_class(vctx, "kpi-value-amber");
    else if (g_strcmp0(classe_css, "kpi-card-coral") == 0) gtk_style_context_add_class(vctx, "kpi-value-coral");
    else gtk_style_context_add_class(vctx, "kpi-value");

    gtk_box_pack_start(GTK_BOX(card), lbl_t, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(card), lbl_v, FALSE, FALSE, 0);

    if (out_valeur_label) *out_valeur_label = lbl_v;
    return card;
}
