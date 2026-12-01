#include <gtk/gtk.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif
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
#ifdef _WIN32
    _mkdir("data");
#else
    mkdir("data", 0777);
#endif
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

static GtkWidget *create_section_title(const char *title) {
    GtkWidget *label = gtk_label_new(NULL);
    char markup[256];
    g_snprintf(markup, sizeof markup,
               "<span foreground=\"#1E293B\"><b>%s</b></span>", title);
    gtk_label_set_markup(GTK_LABEL(label), markup);
    gtk_label_set_xalign(GTK_LABEL(label), 0);
    return label;
}

static void apply_theme(void) {
    GtkCssProvider *provider = gtk_css_provider_new();
    const char *css =
        "window, dialog { background-color: #EEF2F6; }\n"
        "label { color: #334155; }\n"
        "#app-header { background: #172033; }\n"
        "#app-header label { color: #FFFFFF; }\n"
        "#header-subtitle { color: #A9B7CC; }\n"
        "#content-area { background: #EEF2F6; }\n"
        "#panel { background: #FFFFFF; border: 1px solid #DDE5EE; "
        "border-radius: 12px; box-shadow: 0 4px 14px rgba(30,41,59,0.06); }\n"
        "#panel-title { color: #1E293B; font-size: 13pt; font-weight: 700; "
        "padding-bottom: 6px; }\n"
        "#field-grid label { font-weight: 600; color: #475569; }\n"
        "entry, combobox { min-height: 36px; padding: 4px 8px; "
        "border: 1px solid #CBD5E1; border-radius: 7px; background: #FFFFFF; }\n"
        "entry:focus, combobox:focus { border-color: #2563EB; }\n"
        "button { min-height: 38px; border: 1px solid #CBD5E1; "
        "border-radius: 7px; background: #FFFFFF; color: #1E293B; "
        "font-weight: 700; padding: 6px 14px; }\n"
        "button:hover { background: #F1F5F9; border-color: #94A3B8; }\n"
        "#primary-action { background: #2563EB; border: none; color: #FFFFFF; }\n"
        "#primary-action:hover { background: #1D4ED8; }\n"
        "#success-action { background: #0F766E; border: none; color: #FFFFFF; }\n"
        "#success-action:hover { background: #115E59; }\n"
        "treeview { border: 1px solid #E2E8F0; border-radius: 8px; "
        "background: #FFFFFF; color: #334155; }\n"
        "treeview header button { background: #F8FAFC; color: #475569; "
        "font-weight: 700; border: none; border-bottom: 1px solid #E2E8F0; "
        "border-radius: 0; min-height: 38px; }\n"
        "textview { border: 1px solid #E2E8F0; border-radius: 8px; "
        "background: #F8FAFC; padding: 10px; }\n"
        "#stats-box { background: #F8FAFC; border: 1px solid #E2E8F0; "
        "border-radius: 8px; padding: 14px; }\n"
        "#status-bar { background: #E8EEF7; border: 1px solid #D8E1EC; "
        "border-radius: 8px; color: #334155; padding: 10px 12px; "
        "font-weight: 600; }\n";

    gtk_css_provider_load_from_data(provider, css, -1, NULL);
    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(), GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(provider);
}

static GtkWidget *create_panel(void) {
    GtkWidget *panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_name(panel, "panel");
    gtk_container_set_border_width(GTK_CONTAINER(panel), 16);
    return panel;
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
    gtk_window_set_title(GTK_WINDOW(app->window), "Parking Intelligent");
    gtk_window_set_default_size(GTK_WINDOW(app->window), 1180, 760);
    gtk_window_set_resizable(GTK_WINDOW(app->window), TRUE);
    gtk_window_set_position(GTK_WINDOW(app->window), GTK_WIN_POS_CENTER);
    apply_theme();
    g_signal_connect(app->window, "destroy", G_CALLBACK(app_destroy), app);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(app->window), root);

    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_widget_set_name(header, "app-header");
    gtk_container_set_border_width(GTK_CONTAINER(header), 16);
    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_xalign(GTK_LABEL(title), 0);
    gtk_label_set_markup(GTK_LABEL(title), "<b><span size=\"xx-large\">Parking intelligent</span></b>");
    GtkWidget *subtitle = gtk_label_new("Tableau de bord - Gestion des véhicules");
    gtk_label_set_xalign(GTK_LABEL(subtitle), 0);
    gtk_widget_set_name(subtitle, "header-subtitle");
    gtk_box_pack_start(GTK_BOX(header), title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(header), subtitle, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), header, FALSE, FALSE, 0);

    GtkWidget *content = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
    gtk_widget_set_name(content, "content-area");
    gtk_widget_set_margin_start(content, 14);
    gtk_widget_set_margin_end(content, 14);
    gtk_widget_set_margin_top(content, 14);
    gtk_widget_set_margin_bottom(content, 14);
    gtk_box_pack_start(GTK_BOX(root), content, TRUE, TRUE, 0);

    GtkWidget *left_card = create_panel();
    GtkWidget *left = left_card;
    gtk_box_pack_start(GTK_BOX(content), left_card, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(left), create_section_title("Places de stationnement"),
                       FALSE, FALSE, 0);

    GtkWidget *places_view = create_places_view(app);
    GtkWidget *places_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_size_request(places_scroll, 570, 300);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(places_scroll),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(places_scroll), places_view);
    gtk_box_pack_start(GTK_BOX(left), places_scroll, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(left), create_section_title("File d'attente"),
                       FALSE, FALSE, 2);

    app->queue_text = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(app->queue_text), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(app->queue_text), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(app->queue_text), GTK_WRAP_WORD_CHAR);
    gtk_widget_set_size_request(app->queue_text, -1, 150);
    gtk_widget_set_margin_start(app->queue_text, 4);
    gtk_widget_set_margin_end(app->queue_text, 4);
    gtk_box_pack_start(GTK_BOX(left), app->queue_text, FALSE, FALSE, 0);

    GtkWidget *right_card = create_panel();
    GtkWidget *right = right_card;
    gtk_widget_set_size_request(right_card, 390, -1);
    gtk_box_pack_start(GTK_BOX(content), right_card, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(right), create_section_title("Gestion des véhicules"),
                       FALSE, FALSE, 0);

    GtkWidget *form = gtk_grid_new();
    gtk_widget_set_name(form, "field-grid");
    gtk_grid_set_row_spacing(GTK_GRID(form), 8);
    gtk_grid_set_column_spacing(GTK_GRID(form), 8);
    gtk_widget_set_hexpand(form, TRUE);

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
    gtk_widget_set_name(enter_button, "primary-action");
    g_signal_connect(enter_button, "clicked", G_CALLBACK(on_entree), app);
    gtk_grid_attach(GTK_GRID(form), enter_button, 0, 3, 3, 1);

    gtk_grid_attach(GTK_GRID(form), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), 0, 4, 3, 1);

    gtk_grid_attach(GTK_GRID(form), gtk_label_new("Plaque a sortir:"), 0, 5, 1, 1);
    app->plaque_sortie = gtk_entry_new();
    gtk_grid_attach(GTK_GRID(form), app->plaque_sortie, 1, 5, 2, 1);

    GtkWidget *exit_button = gtk_button_new_with_label("Sortie");
    gtk_widget_set_name(exit_button, "primary-action");
    g_signal_connect(exit_button, "clicked", G_CALLBACK(on_sortie), app);
    gtk_grid_attach(GTK_GRID(form), exit_button, 0, 6, 3, 1);

    gtk_grid_attach(GTK_GRID(form), gtk_label_new("Rechercher:"), 0, 7, 1, 1);
    app->plaque_recherche = gtk_entry_new();
    gtk_grid_attach(GTK_GRID(form), app->plaque_recherche, 1, 7, 2, 1);

    GtkWidget *search_button = gtk_button_new_with_label("Rechercher");
    g_signal_connect(search_button, "clicked", G_CALLBACK(on_recherche), app);
    gtk_grid_attach(GTK_GRID(form), search_button, 0, 8, 3, 1);

    gtk_box_pack_start(GTK_BOX(right), form, FALSE, FALSE, 4);

    GtkWidget *actions = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_halign(actions, GTK_ALIGN_FILL);

    GtkWidget *save_button = gtk_button_new_with_label("Sauvegarder");
    gtk_widget_set_name(save_button, "success-action");
    g_signal_connect(save_button, "clicked", G_CALLBACK(on_sauvegarder), app);
    gtk_box_pack_start(GTK_BOX(actions), save_button, TRUE, TRUE, 0);

    GtkWidget *load_button = gtk_button_new_with_label("Charger");
    g_signal_connect(load_button, "clicked", G_CALLBACK(on_charger), app);
    gtk_box_pack_start(GTK_BOX(actions), load_button, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(right), actions, FALSE, FALSE, 4);

    gtk_box_pack_start(GTK_BOX(right), create_section_title("Statistiques"),
                       FALSE, FALSE, 4);

    app->stats_label = gtk_label_new("");
    gtk_widget_set_name(app->stats_label, "stats-box");
    gtk_label_set_xalign(GTK_LABEL(app->stats_label), 0);
    gtk_label_set_line_wrap(GTK_LABEL(app->stats_label), TRUE);
    gtk_widget_set_margin_start(app->stats_label, 8);
    gtk_widget_set_margin_end(app->stats_label, 8);
    gtk_widget_set_margin_top(app->stats_label, 8);
    gtk_widget_set_margin_bottom(app->stats_label, 8);
    gtk_box_pack_start(GTK_BOX(right), app->stats_label, FALSE, FALSE, 0);

    app->status = gtk_label_new("Pret.");
    gtk_widget_set_name(app->status, "status-bar");
    gtk_label_set_xalign(GTK_LABEL(app->status), 0);
    gtk_label_set_line_wrap(GTK_LABEL(app->status), TRUE);
    gtk_widget_set_margin_top(app->status, 8);
    gtk_box_pack_end(GTK_BOX(right), app->status, FALSE, FALSE, 8);

    refresh(app);
    gtk_widget_show_all(app->window);
}

int main(int argc, char **argv) {
    GtkApplication *gtk_app = gtk_application_new(
        "tn.parking.smart", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(gtk_app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(gtk_app), argc, argv);
    g_object_unref(gtk_app);
    return status;
}
