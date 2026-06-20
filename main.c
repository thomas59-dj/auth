#include <gtk/gtk.h>
#include "crypto.h"
#include "data.h"
#include "ui.h"

int main(int argc, char *argv[]) {
    gtk_init(&argc, &argv);

    if (crypto_init() != 0) {
        g_critical("Impossible d'initialiser libsodium. Arrêt.");
        return 1;
    }

    if (!data_exists()) {
        // Premier démarrage : aller directement à la fenêtre de mise à jour
        ui_show_update_window();
    } else {
        // Démarrage normal : fenêtre d'authentification
        ui_show_auth_window();
    }

    gtk_main();
    return 0;
}
