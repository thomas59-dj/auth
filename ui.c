#include "ui.h"
#include "crypto.h"
#include "data.h"
#include <string.h>
#include <gdk/gdk.h>

/* ------------------------------------------------------------------ */
/*  Données globales de session                                        */
/* ------------------------------------------------------------------ */
static AuthData g_auth;
static int      g_auth_loaded = 0;

static void ensure_auth_loaded(void) {
    if (!g_auth_loaded) {
        data_load(&g_auth);
        g_auth_loaded = 1;
    }
}

/* ------------------------------------------------------------------ */
/*  Helpers UI                                                         */
/* ------------------------------------------------------------------ */
static void show_alert(GtkWindow *parent, const char *msg) {
    GtkWidget *dlg = gtk_message_dialog_new(
        parent,
        GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_WARNING,
        GTK_BUTTONS_OK,
        "%s", msg);
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
}

static void fullscreen_grab(GtkWidget *window) {
    gtk_window_set_decorated(GTK_WINDOW(window), FALSE);
    gtk_window_fullscreen(GTK_WINDOW(window));
    gtk_window_set_keep_above(GTK_WINDOW(window), TRUE);
    gtk_window_set_skip_taskbar_hint(GTK_WINDOW(window), TRUE);
    gtk_window_set_skip_pager_hint(GTK_WINDOW(window), TRUE);
}

/* ------------------------------------------------------------------ */
/*  FENÊTRE DE MISE À JOUR                                             */
/* ------------------------------------------------------------------ */
typedef struct {
    GtkWidget *window;
    GtkWidget *entry_p1;
    GtkWidget *entry_p2;
    GtkWidget *entry_p3;
    GtkWidget *entry_urgence;
} UpdateCtx;

static void on_update_cancel(GtkButton *btn, gpointer data) {
    UpdateCtx *ctx = (UpdateCtx *)data;
    gtk_widget_destroy(ctx->window);
    g_free(ctx);
    gtk_main_quit();
}

static void on_update_validate(GtkButton *btn, gpointer data) {
    UpdateCtx *ctx = (UpdateCtx *)data;

    const char *p1 = gtk_entry_get_text(GTK_ENTRY(ctx->entry_p1));
    const char *p2 = gtk_entry_get_text(GTK_ENTRY(ctx->entry_p2));
    const char *p3 = gtk_entry_get_text(GTK_ENTRY(ctx->entry_p3));
    const char *pu = gtk_entry_get_text(GTK_ENTRY(ctx->entry_urgence));

    // Règles métier : les 3 mots de passe doivent être distincts
    if (strcmp(p1, p2) == 0 || strcmp(p1, p3) == 0 || strcmp(p2, p3) == 0) {
        show_alert(GTK_WINDOW(ctx->window), "Champ non accepté : les mots de passe doivent être différents.");
        return;
    }
    if (strlen(p1) == 0 || strlen(p2) == 0 || strlen(p3) == 0 || strlen(pu) == 0) {
        show_alert(GTK_WINDOW(ctx->window), "Champ non accepté : tous les champs sont obligatoires.");
        return;
    }

    AuthData new_auth;
    memset(&new_auth, 0, sizeof(new_auth));

    if (crypto_hash_password(p1, new_auth.pass1) != 0 ||
        crypto_hash_password(p2, new_auth.pass2) != 0 ||
        crypto_hash_password(p3, new_auth.pass3) != 0 ||
        crypto_hash_password(pu, new_auth.urgence) != 0) {
        show_alert(GTK_WINDOW(ctx->window), "Erreur de hashage. Réessayez.");
        return;
    }

    if (data_save(&new_auth) != 0) {
        show_alert(GTK_WINDOW(ctx->window), "Erreur d'écriture. Vérifiez les droits sur " AUTH_FILE);
        return;
    }

    // Mise à jour en mémoire
    memcpy(&g_auth, &new_auth, sizeof(g_auth));
    g_auth_loaded = 1;

    // Nettoyage sécurisé
    crypto_secure_zero(&new_auth, sizeof(new_auth));

    gtk_widget_destroy(ctx->window);
    g_free(ctx);
    gtk_main_quit(); // Accès accordé après mise à jour initiale
}

void ui_show_update_window(void) {
    UpdateCtx *ctx = g_new0(UpdateCtx, 1);

    ctx->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(ctx->window), "LOCKER – Mise à jour des accès");
    gtk_window_set_default_size(GTK_WINDOW(ctx->window), 400, 340);
    gtk_window_set_position(GTK_WINDOW(ctx->window), GTK_WIN_POS_CENTER);
    fullscreen_grab(ctx->window);
    g_signal_connect(ctx->window, "delete-event", G_CALLBACK(gtk_false), NULL);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 30);
    gtk_container_add(GTK_CONTAINER(ctx->window), vbox);

    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title), "<b><big>🔑 Mise à jour des authentifications</big></b>");
    gtk_box_pack_start(GTK_BOX(vbox), title, FALSE, FALSE, 0);

    // Champ pass1
    gtk_box_pack_start(GTK_BOX(vbox), gtk_label_new("Nouveau mot de passe principal (N)"), FALSE, FALSE, 0);
    ctx->entry_p1 = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(ctx->entry_p1), FALSE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(ctx->entry_p1), "motpass1");
    gtk_box_pack_start(GTK_BOX(vbox), ctx->entry_p1, FALSE, FALSE, 0);

    // Champ pass2
    gtk_box_pack_start(GTK_BOX(vbox), gtk_label_new("Ancien mot de passe (N-1)"), FALSE, FALSE, 0);
    ctx->entry_p2 = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(ctx->entry_p2), FALSE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(ctx->entry_p2), "motpass2");
    gtk_box_pack_start(GTK_BOX(vbox), ctx->entry_p2, FALSE, FALSE, 0);

    // Champ pass3
    gtk_box_pack_start(GTK_BOX(vbox), gtk_label_new("Ancien mot de passe (N-2)"), FALSE, FALSE, 0);
    ctx->entry_p3 = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(ctx->entry_p3), FALSE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(ctx->entry_p3), "motpass3");
    gtk_box_pack_start(GTK_BOX(vbox), ctx->entry_p3, FALSE, FALSE, 0);

    // Champ urgence
    gtk_box_pack_start(GTK_BOX(vbox), gtk_label_new("Clé de secours (urgence)"), FALSE, FALSE, 0);
    ctx->entry_urgence = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(ctx->entry_urgence), FALSE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(ctx->entry_urgence), "mot_pass_urgence");
    gtk_box_pack_start(GTK_BOX(vbox), ctx->entry_urgence, FALSE, FALSE, 0);

    // Boutons
    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 0);

    GtkWidget *btn_val = gtk_button_new_with_label("✔ Valider");
    GtkWidget *btn_ann = gtk_button_new_with_label("✖ Annuler");
    gtk_box_pack_start(GTK_BOX(hbox), btn_val, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), btn_ann, TRUE, TRUE, 0);

    g_signal_connect(btn_val, "clicked", G_CALLBACK(on_update_validate), ctx);
    g_signal_connect(btn_ann, "clicked", G_CALLBACK(on_update_cancel), ctx);

    gtk_widget_show_all(ctx->window);
}

/* ------------------------------------------------------------------ */
/*  MODE URGENCE                                                        */
/* ------------------------------------------------------------------ */
typedef struct {
    GtkWidget *window;
    GtkWidget *entry;
    GtkWidget *btn_val;
    GtkWidget *status_label;
    int        fail_count;
    gboolean   open_update_after; // si TRUE, ouvre la fenêtre de MAJ après succès
} EmergencyCtx;

static gboolean emergency_unfreeze(gpointer data) {
    EmergencyCtx *ctx = (EmergencyCtx *)data;
    gtk_widget_set_sensitive(ctx->btn_val, TRUE);
    gtk_widget_set_sensitive(ctx->entry, TRUE);
    gtk_label_set_text(GTK_LABEL(ctx->status_label), "Saisissez le mot de passe d'urgence.");
    return G_SOURCE_REMOVE;
}

static void on_emergency_validate(GtkButton *btn, gpointer data) {
    EmergencyCtx *ctx = (EmergencyCtx *)data;
    ensure_auth_loaded();

    const char *input = gtk_entry_get_text(GTK_ENTRY(ctx->entry));
    char buf[512];
    strncpy(buf, input, sizeof(buf) - 1);
    buf[sizeof(buf)-1] = '\0';
    gtk_entry_set_text(GTK_ENTRY(ctx->entry), "");

    if (crypto_verify_password(buf, g_auth.urgence) == 0) {
        crypto_secure_zero(buf, sizeof(buf));
        gtk_widget_destroy(ctx->window);
        gboolean open_upd = ctx->open_update_after;
        g_free(ctx);
        if (open_upd) {
            ui_show_update_window();
        } else {
            gtk_main_quit(); // Accès accordé
        }
        return;
    }

    crypto_secure_zero(buf, sizeof(buf));
    ctx->fail_count++;

    // Paliers de gel : tous les 3 échecs → 30s de freeze
    if (ctx->fail_count % 3 == 0) {
        gtk_widget_set_sensitive(ctx->btn_val, FALSE);
        gtk_widget_set_sensitive(ctx->entry, FALSE);
        char msg[64];
        snprintf(msg, sizeof(msg), "⛔ Interface gelée 30 secondes (échec #%d).", ctx->fail_count);
        gtk_label_set_text(GTK_LABEL(ctx->status_label), msg);
        g_timeout_add_seconds(30, emergency_unfreeze, ctx);
    } else {
        char msg[64];
        snprintf(msg, sizeof(msg), "❌ Mot de passe d'urgence incorrect. (échec #%d)", ctx->fail_count);
        gtk_label_set_text(GTK_LABEL(ctx->status_label), msg);
    }
}

void ui_show_emergency_window(gboolean after_update) {
    EmergencyCtx *ctx = g_new0(EmergencyCtx, 1);
    ctx->fail_count = 0;
    ctx->open_update_after = after_update;

    ctx->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(ctx->window), "LOCKER – Mode Urgence");
    gtk_window_set_default_size(GTK_WINDOW(ctx->window), 400, 220);
    gtk_window_set_position(GTK_WINDOW(ctx->window), GTK_WIN_POS_CENTER);
    fullscreen_grab(ctx->window);
    g_signal_connect(ctx->window, "delete-event", G_CALLBACK(gtk_false), NULL);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 30);
    gtk_container_add(GTK_CONTAINER(ctx->window), vbox);

    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title), "<b><big>🚨 Mode Urgence</big></b>");
    gtk_box_pack_start(GTK_BOX(vbox), title, FALSE, FALSE, 0);

    ctx->status_label = gtk_label_new("Saisissez le mot de passe d'urgence.");
    gtk_box_pack_start(GTK_BOX(vbox), ctx->status_label, FALSE, FALSE, 0);

    ctx->entry = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(ctx->entry), FALSE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(ctx->entry), "Mot de passe d'urgence");
    gtk_box_pack_start(GTK_BOX(vbox), ctx->entry, FALSE, FALSE, 0);

    ctx->btn_val = gtk_button_new_with_label("✔ Valider");
    gtk_box_pack_start(GTK_BOX(vbox), ctx->btn_val, FALSE, FALSE, 0);

    g_signal_connect(ctx->btn_val, "clicked", G_CALLBACK(on_emergency_validate), ctx);
    g_signal_connect(ctx->entry, "activate", G_CALLBACK(on_emergency_validate), ctx);

    gtk_widget_show_all(ctx->window);
}

/* ------------------------------------------------------------------ */
/*  FENÊTRE D'AUTHENTIFICATION PRINCIPALE                              */
/* ------------------------------------------------------------------ */
typedef struct {
    GtkWidget *window;
    GtkWidget *entry;
    GtkWidget *status_label;
    int        attempt;       // tentative en cours (0 à 2)
    int        current_pass;  // index du mot de passe attendu (1, 2 ou 3)
} AuthCtx;

/* Retourne le hash du mot de passe courant selon l'index */
static const char *get_hash_for_attempt(AuthCtx *ctx) {
    switch (ctx->current_pass) {
        case 1: return g_auth.pass1;
        case 2: return g_auth.pass2;
        case 3: return g_auth.pass3;
        default: return g_auth.pass1;
    }
}

static void on_auth_update_clicked(GtkButton *btn, gpointer data) {
    AuthCtx *ctx = (AuthCtx *)data;
    gtk_widget_destroy(ctx->window);
    g_free(ctx);
    ui_show_emergency_window(TRUE); // urgence puis ouvre MAJ
}

static void on_auth_validate(GtkButton *btn, gpointer data) {
    AuthCtx *ctx = (AuthCtx *)data;
    ensure_auth_loaded();

    const char *input = gtk_entry_get_text(GTK_ENTRY(ctx->entry));
    char buf[512];
    strncpy(buf, input, sizeof(buf) - 1);
    buf[sizeof(buf)-1] = '\0';
    gtk_entry_set_text(GTK_ENTRY(ctx->entry), "");

    const char *expected_hash = get_hash_for_attempt(ctx);
    int ok = (crypto_verify_password(buf, expected_hash) == 0);
    crypto_secure_zero(buf, sizeof(buf));

    if (ok) {
        // Succès
        crypto_secure_zero(&g_auth, sizeof(g_auth));
        gtk_widget_destroy(ctx->window);
        g_free(ctx);
        gtk_main_quit(); // Accès au bureau accordé
        return;
    }

    // Échec : on passe au mot de passe suivant (rotation)
    ctx->attempt++;
    ctx->current_pass++;

    if (ctx->attempt >= 3 || ctx->current_pass > 3) {
        // 3 échecs → mode urgence
        gtk_widget_destroy(ctx->window);
        g_free(ctx);
        ui_show_emergency_window(FALSE);
        return;
    }

    char msg[80];
    snprintf(msg, sizeof(msg), "❌ Incorrect. Tentative %d/3 – Mot de passe N-%d attendu.",
             ctx->attempt + 1, ctx->current_pass - 1);
    gtk_label_set_text(GTK_LABEL(ctx->status_label), msg);
}

void ui_show_auth_window(void) {
    ensure_auth_loaded();

    AuthCtx *ctx = g_new0(AuthCtx, 1);
    ctx->attempt      = 0;
    ctx->current_pass = 1;

    ctx->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(ctx->window), "LOCKER – Authentification");
    gtk_window_set_default_size(GTK_WINDOW(ctx->window), 400, 260);
    gtk_window_set_position(GTK_WINDOW(ctx->window), GTK_WIN_POS_CENTER);
    fullscreen_grab(ctx->window);
    g_signal_connect(ctx->window, "delete-event", G_CALLBACK(gtk_false), NULL);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 40);
    gtk_container_add(GTK_CONTAINER(ctx->window), vbox);

    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title), "<b><big>🔒 LOCKER – Verrouillé</big></b>");
    gtk_box_pack_start(GTK_BOX(vbox), title, FALSE, FALSE, 0);

    ctx->status_label = gtk_label_new("Entrez le mot de passe pour déverrouiller.");
    gtk_box_pack_start(GTK_BOX(vbox), ctx->status_label, FALSE, FALSE, 0);

    ctx->entry = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(ctx->entry), FALSE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(ctx->entry), "Mot de passe");
    gtk_box_pack_start(GTK_BOX(vbox), ctx->entry, FALSE, FALSE, 0);

    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 0);

    GtkWidget *btn_val = gtk_button_new_with_label("✔ Valider");
    GtkWidget *btn_upd = gtk_button_new_with_label("⚙ Mise à jour des infos");
    gtk_box_pack_start(GTK_BOX(hbox), btn_val, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), btn_upd, TRUE, TRUE, 0);

    g_signal_connect(btn_val, "clicked", G_CALLBACK(on_auth_validate), ctx);
    g_signal_connect(ctx->entry, "activate", G_CALLBACK(on_auth_validate), ctx);
    g_signal_connect(btn_upd, "clicked", G_CALLBACK(on_auth_update_clicked), ctx);

    gtk_widget_show_all(ctx->window);
}
