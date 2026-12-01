#include <gtk/gtk.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parking.h"
#include "sauvegarde.h"

#define CAPACITE 5
#define FICHIER "data/parking.dat"

typedef struct {
    Parking parking;
    GtkWidget *window;
    GtkWidget *plaque_entree;
    GtkWidget *proprietaire;
    GtkWidget *type;
    GtkWidget *plaque_sortie;
    GtkWidget *plaque_recherche;
    GtkWidget *status;
    GtkWidget *queue_text;
    GtkWidget *stats_label;
    GtkListStore *places_store;
} App;

static void set_status(App *app, const char *text) {
    gtk_label_set_text(GTK_LABEL(app->status), text);
}

static void refresh(App *app) {
    gtk_list_store_clear(app->places_store);

    for (int i = 0; i < app->parking.capacite; i++) {
        Place *place = &app->parking.places[i];
        GtkTreeIter iter;
        char number[16];
        g_snprintf(number, sizeof number, "%d", place->numero);

        gtk_list_store_append(app->places_store, &iter);
        if (place->occupee) {
            gtk_list_store_set(app->places_store, &iter,
                0, number,
                1, place->vehicule.plaque,
                2, nomType(place->vehicule.type),
                3, place->vehicule.proprietaire,
                -1);
        } else {
            gtk_list_store_set(app->places_store, &iter,
                0, number, 1, "Libre", 2, "-", 3, "-", -1);
        }
    }

    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->queue_text));
    gtk_text_buffer_set_text(buffer, "", -1);

    if (fileVide(&app->parking.attente)) {
        gtk_text_buffer_set_text(buffer, "File d'attente vide.", -1);
    } else {
        GtkTextIter end;
        char title[128];
        g_snprintf(title, sizeof title,
                   "File d'attente (%d vehicule(s))\n", app->parking.attente.taille);
        gtk_text_buffer_get_end_iter(buffer, &end);
        gtk_text_buffer_insert(buffer, &end, title, -1);

        int position = 1;
        for (Noeud *n = app->parking.attente.tete; n; n = n->suivant, position++) {
            char line[LEN_PLAQUE + LEN_NOM + 128];
            g_snprintf(line, sizeof line,
                       "#%d  %s - %s - %s\n", position,
                       n->v.plaque, nomType(n->v.type), n->v.proprietaire);
            gtk_text_buffer_get_end_iter(buffer, &end);
            gtk_text_buffer_insert(buffer, &end, line, -1);
        }
    }

    int occupees = placesOccupees(&app->parking);
    double taux = app->parking.capacite
        ? 100.0 * occupees / app->parking.capacite : 0.0;
    double moyenne = app->parking.stats.nb_sorties
        ? app->parking.stats.total_duree_sec
          / app->parking.stats.nb_sorties / 60.0 : 0.0;

    char stats[512];
    g_snprintf(stats, sizeof stats,
        "Occupation: %.1f %% (%d/%d)\n"
        "Entrees: %d  |  Sorties: %d\n"
        "Duree moyenne: %.2f min\n"
        "Recettes: %.3f DT\n"
        "Taille maximale de la file: %d",
        taux, occupees, app->parking.capacite,
        app->parking.stats.nb_entrees,
        app->parking.stats.nb_sorties,
        moyenne,
        app->parking.stats.recettes,
        app->parking.stats.max_file);
    gtk_label_set_text(GTK_LABEL(app->stats_label), stats);
}

static void on_entree(GtkWidget *widget, gpointer data) {
    (void)widget;
    App *app = data;

    char *plaque = g_strdup(gtk_entry_get_text(GTK_ENTRY(app->plaque_entree)));
    char *proprietaire = g_strdup(gtk_entry_get_text(GTK_ENTRY(app->proprietaire)));
    g_strstrip(plaque);
    g_strstrip(proprietaire);

    if (plaque[0] == '\0') {
        set_status(app, "Veuillez saisir une plaque valide.");
        g_free(plaque);
        g_free(proprietaire);
        return;
    }

    Vehicule vehicle = creerVehicule(plaque,
        (TypeVehicule)gtk_combo_box_get_active(GTK_COMBO_BOX(app->type)),
        proprietaire);

    int result = entrerVehicule(&app->parking, vehicle);
    if (result == 1) {
        int index = trouverPlace(&app->parking, plaque);
        char message[128];
        g_snprintf(message, sizeof message,
                   "Vehicule %s gare a la place %d.", plaque,
                   index >= 0 ? app->parking.places[index].numero : 0);
        set_status(app, message);
    } else if (result == 0) {
        char message[128];
        g_snprintf(message, sizeof message,
                   "Parking complet : %s est en file d'attente.", plaque);
        set_status(app, message);
    } else if (result == -1) {
        set_status(app, "Ce vehicule est deja present ou est deja en attente.");
    } else {
        set_status(app, "Erreur memoire lors de l'entree du vehicule.");
    }

    gtk_entry_set_text(GTK_ENTRY(app->plaque_entree), "");
    gtk_entry_set_text(GTK_ENTRY(app->proprietaire), "");
    g_free(plaque);
    g_free(proprietaire);
    refresh(app);
}

static void on_sortie(GtkWidget *widget, gpointer data) {
    (void)widget;
    App *app = data;

    char *plaque = g_strdup(gtk_entry_get_text(GTK_ENTRY(app->plaque_sortie)));
    g_strstrip(plaque);

    if (!sortirVehicule(&app->parking, plaque)) {
        set_status(app, "Vehicule introuvable dans le parking.");
    } else {
        char message[128];
        g_snprintf(message, sizeof message,
                   "Sortie enregistrée pour le vehicule %s.", plaque);
        set_status(app, message);
    }

    gtk_entry_set_text(GTK_ENTRY(app->plaque_sortie), "");
    g_free(plaque);
    refresh(app);
}

static void on_recherche(GtkWidget *widget, gpointer data) {
    (void)widget;
    App *app = data;

    char *plaque = g_strdup(gtk_entry_get_text(GTK_ENTRY(app->plaque_recherche)));
    g_strstrip(plaque);

    int place = trouverPlace(&app->parking, plaque);
    if (place >= 0) {
        char message[512];
        Place *p = &app->parking.places[place];
        g_snprintf(message, sizeof message,
            "Trouve a la place %d: %s | %s | Proprietaire: %s",
            p->numero, p->vehicule.plaque, nomType(p->vehicule.type),
            p->vehicule.proprietaire);
        set_status(app, message);
    } else {
        int position = positionDansFile(&app->parking.attente, plaque);
        if (position > 0) {
            char message[128];
            g_snprintf(message, sizeof message,
                       "Vehicule %s en file d'attente, position %d.", plaque, position);
            set_status(app, message);
        } else {
            set_status(app, "Vehicule introuvable.");
        }
    }

    g_free(plaque);
}

static void assurer_repertoire(void) {
    mkdir("data", 0777);
}

static void on_sauvegarder(GtkWidget *widget, gpointer data) {
    (void)widget;
    App *app = data;
    assurer_repertoire();
    set_status(app, sauvegarderParking(&app->parking, FICHIER)
        ? "Sauvegarde réussie." : "Echec de la sauvegarde.");
}

static void on_charger(GtkWidget *widget, gpointer data) {
    (void)widget;
    App *app = data;
    if (chargerParking(&app->parking, FICHIER)) {
        set_status(app, "Chargement réussi.");
    } else {
        set_status(app, "Echec du chargement ou fichier introuvable.");
    }
    refresh(app);
}

static GtkWidget *create_places_view(App *app) {
    app->places_store = gtk_list_store_new(4,
        G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);

    GtkWidget *view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(app->places_store));

    const char *titles[] = {"Place", "Plaque / état", "Type", "Propriétaire"};
    for (int i = 0; i < 4; i++) {
        GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *column = gtk_tree_view_column_new_with_attributes(
            titles[i], renderer, "text", i, NULL);
        gtk_tree_view_append_column(GTK_TREE_VIEW(view), column);
    }

    return view;
}

static void app_destroy(GtkWidget *widget, gpointer data) {
    (void)widget;
    App *app = data;
    detruireParking(&app->parking);
    g_free(app);
}

static void activate(GtkApplication *gtk_app, gpointer data) {
    (void)data;
    App *app = g_new0(App, 1);

    if (!initParking(&app->parking, CAPACITE)) {
        g_printerr("Erreur memoire\n");
        g_free(app);
        return;
    }

    assurer_repertoire();
    if (chargerParking(&app->parking, FICHIER))
        g_print("Donnees chargees depuis %s\n", FICHIER);

    app->window = gtk_application_window_new(gtk_app);
    gtk_window_set_title(GTK_WINDOW(app->window), "Parking intelligent");
    gtk_window_set_default_size(GTK_WINDOW(app->window), 900, 620);
    g_signal_connect(app->window, "destroy", G_CALLBACK(app_destroy), app);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(root), 12);
    gtk_container_add(GTK_CONTAINER(app->window), root);

    GtkWidget *left = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_box_pack_start(GTK_BOX(root), left, TRUE, TRUE, 0);

    GtkWidget *places_title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(places_title), "<b>Places de stationnement</b>");
    gtk_box_pack_start(GTK_BOX(left), places_title, FALSE, FALSE, 0);

    GtkWidget *places_view = create_places_view(app);
    GtkWidget *places_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_size_request(places_scroll, 500, 250);
    gtk_container_add(GTK_CONTAINER(places_scroll), places_view);
    gtk_box_pack_start(GTK_BOX(left), places_scroll, TRUE, TRUE, 0);

    GtkWidget *queue_title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(queue_title), "<b>File d'attente</b>");
    gtk_box_pack_start(GTK_BOX(left), queue_title, FALSE, FALSE, 0);

    app->queue_text = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(app->queue_text), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(app->queue_text), FALSE);
    gtk_widget_set_size_request(app->queue_text, -1, 120);
    gtk_box_pack_start(GTK_BOX(left), app->queue_text, FALSE, FALSE, 0);

    GtkWidget *right = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_box_pack_start(GTK_BOX(root), right, FALSE, FALSE, 0);

    GtkWidget *form = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(form), 6);
    gtk_grid_set_column_spacing(GTK_GRID(form), 6);

    gtk_grid_attach(GTK_GRID(form), gtk_label_new("Plaque:"), 0, 0, 1, 1);
    app->plaque_entree = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->plaque_entree), "ABC-1234");
    gtk_grid_attach(GTK_GRID(form), app->plaque_entree, 1, 0, 2, 1);

    gtk_grid_attach(GTK_GRID(form), gtk_label_new("Proprietaire:"), 0, 1, 1, 1);
    app->proprietaire = gtk_entry_new();
    gtk_grid_attach(GTK_GRID(form), app->proprietaire, 1, 1, 2, 1);

    gtk_grid_attach(GTK_GRID(form), gtk_label_new("Type:"), 0, 2, 1, 1);
    app->type = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->type), "Voiture");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->type), "Moto");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->type), "Camion");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app->type), 0);
    gtk_grid_attach(GTK_GRID(form), app->type, 1, 2, 2, 1);

    GtkWidget *enter_button = gtk_button_new_with_label("Entree");
    g_signal_connect(enter_button, "clicked", G_CALLBACK(on_entree), app);
    gtk_grid_attach(GTK_GRID(form), enter_button, 0, 3, 3, 1);

    gtk_grid_attach(GTK_GRID(form), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), 0, 4, 3, 1);

    gtk_grid_attach(GTK_GRID(form), gtk_label_new("Plaque a sortir:"), 0, 5, 1, 1);
    app->plaque_sortie = gtk_entry_new();
    gtk_grid_attach(GTK_GRID(form), app->plaque_sortie, 1, 5, 2, 1);

    GtkWidget *exit_button = gtk_button_new_with_label("Sortie");
    g_signal_connect(exit_button, "clicked", G_CALLBACK(on_sortie), app);
    gtk_grid_attach(GTK_GRID(form), exit_button, 0, 6, 3, 1);

    gtk_grid_attach(GTK_GRID(form), gtk_label_new("Rechercher:"), 0, 7, 1, 1);
    app->plaque_recherche = gtk_entry_new();
    gtk_grid_attach(GTK_GRID(form), app->plaque_recherche, 1, 7, 2, 1);

    GtkWidget *search_button = gtk_button_new_with_label("Rechercher");
    g_signal_connect(search_button, "clicked", G_CALLBACK(on_recherche), app);
    gtk_grid_attach(GTK_GRID(form), search_button, 0, 8, 3, 1);

    gtk_box_pack_start(GTK_BOX(right), form, FALSE, FALSE, 0);

    GtkWidget *save_button = gtk_button_new_with_label("Sauvegarder");
    g_signal_connect(save_button, "clicked", G_CALLBACK(on_sauvegarder), app);
    gtk_box_pack_start(GTK_BOX(right), save_button, FALSE, FALSE, 4);

    GtkWidget *load_button = gtk_button_new_with_label("Charger");
    g_signal_connect(load_button, "clicked", G_CALLBACK(on_charger), app);
    gtk_box_pack_start(GTK_BOX(right), load_button, FALSE, FALSE, 4);

    GtkWidget *stats_title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(stats_title), "<b>Statistiques</b>");
    gtk_box_pack_start(GTK_BOX(right), stats_title, FALSE, FALSE, 4);

    app->stats_label = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(app->stats_label), 0);
    gtk_box_pack_start(GTK_BOX(right), app->stats_label, FALSE, FALSE, 0);

    app->status = gtk_label_new("Pret.");
    gtk_label_set_xalign(GTK_LABEL(app->status), 0);
    gtk_label_set_line_wrap(GTK_LABEL(app->status), TRUE);
    gtk_box_pack_end(GTK_BOX(right), app->status, FALSE, FALSE, 4);

    refresh(app);
    gtk_widget_show_all(app->window);
}

int main(int argc, char **argv) {
    GtkApplication *gtk_app = gtk_application_new(
        "tn.parking.smart", G_APPLICATION_FLAGS_NONE);
    g_signal_connect(gtk_app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(gtk_app), argc, argv);
    g_object_unref(gtk_app);
    return status;
}
