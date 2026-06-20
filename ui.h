#ifndef UI_H
#define UI_H

#include <gtk/gtk.h>

// Fenêtre d'authentification principale
void ui_show_auth_window(void);

// Fenêtre de mise à jour des mots de passe
void ui_show_update_window(void);

// Mode urgence (appelé après 3 échecs ou via bouton mise à jour)
void ui_show_emergency_window(gboolean after_update);

#endif
