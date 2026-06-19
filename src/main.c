#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <direct.h>
#include <sqlite3.h>
#include "database.h"
#include "ai_service.h"

static const char DATABASE_PATH[] = "data/student_management.db";

static int create_data_folder(void) {
    struct stat st;
    if (stat("data", &st) == 0) {
        return 1;
    }
    if (_mkdir("data") == 0) {
        return 1;
    }
    return 0;
}

static void print_json_string(const char *value) {
    if (!value) {
        value = "";
    }
    putchar('"');
    for (const unsigned char *ptr = (const unsigned char *)value; *ptr; ptr++) {
        switch (*ptr) {
            case '"': printf("\\\""); break;
            case '\\': printf("\\\\"); break;
            case '\b': printf("\\b"); break;
            case '\f': printf("\\f"); break;
            case '\n': printf("\\n"); break;
            case '\r': printf("\\r"); break;
            case '\t': printf("\\t"); break;
            default:
                if (*ptr < 0x20) {
                    printf("\\u%04x", *ptr);
                } else {
                    putchar(*ptr);
                }
        }
    }
    putchar('"');
}

static void print_student_short(const Student *student) {
    printf("    {\n");
    printf("      \"id\": %d,\n", student->id);
    printf("      \"name\": "); print_json_string(student->name); printf(",\n");
    printf("      \"email\": "); print_json_string(student->email); printf(",\n");
    printf("      \"grade\": %.2f,\n", student->grade);
    printf("      \"absences\": %d,\n", student->absences);
    printf("      \"subject_status\": "); print_json_string(student->subject_status); printf(",\n");
    printf("      \"unpaid_balance\": %.2f,\n", student->unpaid_balance);
    printf("      \"timetable_hash\": "); print_json_string(student->timetable_hash); printf("\n");
    printf("    }");
}

static void print_event_list(Event *events, int event_count) {
    printf("  [\n");
    for (int i = 0; i < event_count; i++) {
        printf("    {\n");
        printf("      \"id\": %d,\n", events[i].id);
        printf("      \"title\": "); print_json_string(events[i].title); printf(",\n");
        printf("      \"description\": "); print_json_string(events[i].description); printf(",\n");
        printf("      \"date\": "); print_json_string(events[i].date); printf("\n");
        printf("    }");
        if (i < event_count - 1) {
            printf(",\n");
        } else {
            printf("\n");
        }
    }
    printf("  ]\n");
}

int main(void) {
    const char *api_key = getenv("AI_API_KEY");
    if (!api_key) {
        fprintf(stderr, "Erreur : la variable d'environnement AI_API_KEY n'est pas définie.\n");
        return 1;
    }

    if (!create_data_folder()) {
        fprintf(stderr, "Erreur : impossible de créer le dossier data/.\n");
        return 1;
    }

    sqlite3 *db = NULL;
    if (sqlite3_open(DATABASE_PATH, &db) != SQLITE_OK) {
        fprintf(stderr, "Erreur SQLite ouverture : %s\n", sqlite3_errmsg(db));
        return 1;
    }

    if (init_database(db) != 0) {
        fprintf(stderr, "Erreur d'initialisation de la base de données.\n");
        sqlite3_close(db);
        return 1;
    }

    printf("{\n  \"simulation\": \"student_access\",\n  \"role\": \"student\",\n");
    char role[16] = {0};
    int student_id = -1;
    if (verify_user_login(db, "student_user", "student123", role, sizeof(role), &student_id) != 0) {
        fprintf(stderr, "Erreur de connexion étudiante.\n");
        sqlite3_close(db);
        return 1;
    }

    Student student = {0};
    if (query_student_by_id(db, student_id, &student) != 0) {
        fprintf(stderr, "Impossible de récupérer les données de l'étudiant.\n");
        sqlite3_close(db);
        return 1;
    }

    Event *events = NULL;
    int event_count = 0;
    if (query_events(db, &events, &event_count) != 0) {
        fprintf(stderr, "Impossible de charger les événements.\n");
    }

    char *advice = fetch_pedagogical_advice(&student);
    printf("  \"student_dashboard\": {\n");
    printf("    \"name\": "); print_json_string(student.name); printf(",\n");
    printf("    \"grade\": %.2f,\n", student.grade);
    printf("    \"absences\": %d,\n", student.absences);
    printf("    \"subject_status\": "); print_json_string(student.subject_status); printf(",\n");
    printf("    \"unpaid_balance\": %.2f,\n", student.unpaid_balance);
    printf("    \"timetable_hash\": "); print_json_string(student.timetable_hash); printf(",\n");
    printf("    \"events\": \n");
    print_event_list(events, event_count);
    printf("  },\n");
    printf("  \"ai_pedagogical_advice\": %s\n", advice ? advice : "{\"message\":\"Aucune réponse IA disponible.\"}");
    printf("}\n\n");

    free(advice);
    free_event_array(events);

    printf("{\n  \"simulation\": \"prof_access\",\n  \"role\": \"prof\",\n  \"user\": \"prof_user\",\n");
    if (prof_update_grades_and_absences(db, student_id, 10.5, 4) != 0) {
        fprintf(stderr, "Erreur de mise à jour des notes/absences par le professeur.\n");
    }

    Student *student_list = NULL;
    int student_count = 0;
    if (query_all_students(db, &student_list, &student_count) != 0) {
        fprintf(stderr, "Impossible de récupérer la liste des étudiants.\n");
    }

    printf("  \"updated_students\": [\n");
    for (int i = 0; i < student_count; i++) {
        print_student_short(&student_list[i]);
        if (i < student_count - 1) {
            printf(",\n");
        } else {
            printf("\n");
        }
    }
    printf("  ]\n}\n\n");

    free_student_array(student_list);

    printf("{\n  \"simulation\": \"admin_access\",\n  \"role\": \"admin\",\n  \"user\": \"admin_user\",\n");
    if (admin_update_payment(db, student_id, 2500.00) != 0) {
        fprintf(stderr, "Erreur de mise à jour du paiement par l'administrateur.\n");
    }

    if (query_all_students(db, &student_list, &student_count) != 0) {
        fprintf(stderr, "Impossible de récupérer la liste des étudiants après mise à jour.\n");
    }
    if (query_events(db, &events, &event_count) != 0) {
        fprintf(stderr, "Impossible de récupérer les événements après mise à jour.\n");
    }

    printf("  \"admin_task\": \"update_payment\",\n");
    printf("  \"updated_payment\": {\n");
    printf("    \"student_id\": %d,\n", student_id);
    printf("    \"new_balance\": 2500.00\n");
    printf("  },\n");
    printf("  \"students\": [\n");
    for (int i = 0; i < student_count; i++) {
        print_student_short(&student_list[i]);
        if (i < student_count - 1) {
            printf(",\n");
        } else {
            printf("\n");
        }
    }
    printf("  ],\n");
    printf("  \"events\": \n");
    print_event_list(events, event_count);
    printf("}\n");

    free_student_array(student_list);
    free_event_array(events);
    sqlite3_close(db);
    return 0;
}
