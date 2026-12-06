#ifndef GUI_STYLE_H
#define GUI_STYLE_H

#include <gtk/gtk.h>

void appliquer_theme_eco_gtk(void);
GtkWidget *creer_carte_kpi(const char *titre, const char *icone, const char *classe_css, GtkWidget **out_valeur_label);

#endif
