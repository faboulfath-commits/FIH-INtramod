#include "database.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static int execute_sql(sqlite3 *db, const char *sql) {
    char *error = NULL;
    int rc = sqlite3_exec(db, sql, NULL, NULL, &error);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite erreur d'exécution: %s\n", error ? error : "message inconnu");
        sqlite3_free(error);
    }
    return rc;
}

static int get_user_id(sqlite3 *db, const char *username, int *out_user_id) {
    const char *sql = "SELECT id FROM users WHERE username = ?;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare get_user_id: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        *out_user_id = sqlite3_column_int(stmt, 0);
        sqlite3_finalize(stmt);
        return 0;
    }
    sqlite3_finalize(stmt);
    return 1;
}

static int insert_user(sqlite3 *db, const char *username, const char *password, const char *role, int *out_user_id) {
    const char *sql = "INSERT OR IGNORE INTO users (username, password, role) VALUES (?, ?, ?);";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare insert_user: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, password, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, role, -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "SQLite erreur insert_user: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    return get_user_id(db, username, out_user_id);
}

static int insert_student_record(sqlite3 *db, const Student *student) {
    const char *sql = "INSERT OR IGNORE INTO students (user_id, name, email, grade, absences, subject_status, unpaid_balance, timetable_hash) VALUES (?, ?, ?, ?, ?, ?, ?, ?);";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare insert_student_record: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_int(stmt, 1, student->user_id);
    sqlite3_bind_text(stmt, 2, student->name, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, student->email, -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 4, student->grade);
    sqlite3_bind_int(stmt, 5, student->absences);
    sqlite3_bind_text(stmt, 6, student->subject_status, -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 7, student->unpaid_balance);
    sqlite3_bind_text(stmt, 8, student->timetable_hash, -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "SQLite erreur insert_student_record: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    return 0;
}

static int insert_event_record(sqlite3 *db, const Event *event) {
    const char *sql = "INSERT OR IGNORE INTO events (title, description, date) VALUES (?, ?, ?);";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare insert_event_record: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_text(stmt, 1, event->title, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, event->description, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, event->date, -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "SQLite erreur insert_event_record: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    return 0;
}

static int student_exists_for_user(sqlite3 *db, int user_id) {
    const char *sql = "SELECT id FROM students WHERE user_id = ?;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        sqlite3_finalize(stmt);
        return 0;
    }
    sqlite3_bind_int(stmt, 1, user_id);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_ROW;
}

static int select_student_id_by_user(sqlite3 *db, int user_id, int *out_student_id) {
    const char *sql = "SELECT id FROM students WHERE user_id = ?;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return 1;
    }
    sqlite3_bind_int(stmt, 1, user_id);
    rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        *out_student_id = sqlite3_column_int(stmt, 0);
        sqlite3_finalize(stmt);
        return 0;
    }
    sqlite3_finalize(stmt);
    return 1;
}

static int username_from_email(const char *email, char *username, size_t capacity) {
    const char *end = strchr(email, '@');
    size_t length = end ? (size_t)(end - email) : strlen(email);
    if (length == 0 || length >= capacity) {
        return 1;
    }
    strncpy(username, email, length);
    username[length] = '\0';
    return 0;
}

int init_database(sqlite3 *db) {
    if (!db) {
        return 1;
    }

    if (execute_sql(db, "PRAGMA foreign_keys = ON;") != SQLITE_OK) {
        return 1;
    }

    const char *sql_users =
        "CREATE TABLE IF NOT EXISTS users ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "username TEXT UNIQUE NOT NULL,"
        "password TEXT NOT NULL,"
        "role TEXT NOT NULL CHECK(role IN ('admin','prof','student'))"
        ");";

    const char *sql_students =
        "CREATE TABLE IF NOT EXISTS students ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "user_id INTEGER UNIQUE NOT NULL,"
        "name TEXT NOT NULL,"
        "email TEXT NOT NULL,"
        "grade REAL NOT NULL DEFAULT 0.0,"
        "absences INTEGER NOT NULL DEFAULT 0,"
        "subject_status TEXT NOT NULL,"
        "unpaid_balance REAL NOT NULL DEFAULT 0.0,"
        "timetable_hash TEXT NOT NULL,"
        "FOREIGN KEY(user_id) REFERENCES users(id) ON DELETE CASCADE"
        ");";

    const char *sql_events =
        "CREATE TABLE IF NOT EXISTS events ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "title TEXT NOT NULL,"
        "description TEXT NOT NULL,"
        "date TEXT NOT NULL"
        ");";

    if (execute_sql(db, sql_users) != SQLITE_OK) return 1;
    if (execute_sql(db, sql_students) != SQLITE_OK) return 1;
    if (execute_sql(db, sql_events) != SQLITE_OK) return 1;

    int admin_id = 0;
    int prof_id = 0;
    int student_user_id = 0;

    if (insert_user(db, "admin_user", "admin123", "admin", &admin_id) != 0) return 1;
    if (insert_user(db, "prof_user", "prof123", "prof", &prof_id) != 0) return 1;
    if (insert_user(db, "student_user", "student123", "student", &student_user_id) != 0) return 1;

    if (!student_exists_for_user(db, student_user_id)) {
        Student ahmed = {0};
        ahmed.user_id = student_user_id;
        strncpy(ahmed.name, "Ahmed El Mokrani", sizeof(ahmed.name) - 1);
        strncpy(ahmed.email, "ahmed.elmokrani@esisa.ma", sizeof(ahmed.email) - 1);
        ahmed.grade = 8.0;
        ahmed.absences = 6;
        strncpy(ahmed.subject_status, "Rattrapage", sizeof(ahmed.subject_status) - 1);
        ahmed.unpaid_balance = 4500.0;
        strncpy(ahmed.timetable_hash, "Lundi: Math;Mardi: Info;Mercredi: Physique;Jeudi: Anglais;Vendredi: Projet", sizeof(ahmed.timetable_hash) - 1);
        if (insert_student_record(db, &ahmed) != 0) return 1;
    }

    Event event1 = {0};
    strncpy(event1.title, "Journée d'intégration", sizeof(event1.title) - 1);
    strncpy(event1.description, "Accueil des nouveaux étudiants et présentation des équipes pédagogiques.", sizeof(event1.description) - 1);
    strncpy(event1.date, "2026-09-05", sizeof(event1.date) - 1);
    if (insert_event_record(db, &event1) != 0) return 1;

    Event event2 = {0};
    strncpy(event2.title, "Atelier IA pédagogique", sizeof(event2.title) - 1);
    strncpy(event2.description, "Session interactive sur l'accompagnement personnalisé avec l'IA.", sizeof(event2.description) - 1);
    strncpy(event2.date, "2026-10-12", sizeof(event2.date) - 1);
    if (insert_event_record(db, &event2) != 0) return 1;

    return 0;
}

int verify_user_login(sqlite3 *db, const char *username, const char *password, char *out_role, size_t role_size, int *out_student_id) {
    if (!db || !username || !password || !out_role) {
        return 1;
    }

    const char *sql = "SELECT id, role FROM users WHERE username = ? AND password = ?;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare verify_user_login: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, password, -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    if (rc != SQLITE_ROW) {
        sqlite3_finalize(stmt);
        return 1;
    }

    int user_id = sqlite3_column_int(stmt, 0);
    const unsigned char *role_text = sqlite3_column_text(stmt, 1);
    if (role_text) {
        strncpy(out_role, (const char *)role_text, role_size - 1);
        out_role[role_size - 1] = '\0';
    } else {
        out_role[0] = '\0';
    }
    sqlite3_finalize(stmt);

    if (out_student_id) {
        *out_student_id = -1;
        if (strcmp(out_role, "student") == 0) {
            if (select_student_id_by_user(db, user_id, out_student_id) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

int admin_add_student(sqlite3 *db, const Student *student, int *out_student_id) {
    if (!db || !student || !out_student_id) {
        return 1;
    }

    char username[64] = {0};
    if (username_from_email(student->email, username, sizeof(username)) != 0) {
        return 1;
    }

    int user_id = 0;
    if (insert_user(db, username, "student123", "student", &user_id) != 0) {
        return 1;
    }

    Student copy = *student;
    copy.user_id = user_id;
    if (insert_student_record(db, &copy) != 0) {
        return 1;
    }

    const char *sql = "SELECT id FROM students WHERE user_id = ?;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare admin_add_student: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_int(stmt, 1, user_id);
    rc = sqlite3_step(stmt);
    if (rc != SQLITE_ROW) {
        sqlite3_finalize(stmt);
        return 1;
    }
    *out_student_id = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return 0;
}

int admin_delete_student(sqlite3 *db, int student_id) {
    if (!db || student_id <= 0) {
        return 1;
    }
    const char *sql = "DELETE FROM users WHERE id = (SELECT user_id FROM students WHERE id = ?);";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare admin_delete_student: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_int(stmt, 1, student_id);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : 1;
}

int prof_update_grades_and_absences(sqlite3 *db, int student_id, double new_grade, int new_absences) {
    if (!db || student_id <= 0) {
        return 1;
    }
    const char *sql = "UPDATE students SET grade = ?, absences = ? WHERE id = ?;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare prof_update_grades_and_absences: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_double(stmt, 1, new_grade);
    sqlite3_bind_int(stmt, 2, new_absences);
    sqlite3_bind_int(stmt, 3, student_id);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : 1;
}

int admin_update_payment(sqlite3 *db, int student_id, double new_balance) {
    if (!db || student_id <= 0) {
        return 1;
    }
    const char *sql = "UPDATE students SET unpaid_balance = ? WHERE id = ?;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare admin_update_payment: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_double(stmt, 1, new_balance);
    sqlite3_bind_int(stmt, 2, student_id);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? 0 : 1;
}

int query_events(sqlite3 *db, Event **out_events, int *out_count) {
    if (!db || !out_events || !out_count) {
        return 1;
    }
    *out_events = NULL;
    *out_count = 0;
    const char *sql = "SELECT id, title, description, date FROM events ORDER BY date ASC;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare query_events: %s\n", sqlite3_errmsg(db));
        return 1;
    }

    int capacity = 4;
    Event *events = malloc(sizeof(Event) * capacity);
    if (!events) {
        sqlite3_finalize(stmt);
        return 1;
    }

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (*out_count >= capacity) {
            capacity *= 2;
            Event *next = realloc(events, sizeof(Event) * capacity);
            if (!next) {
                free(events);
                sqlite3_finalize(stmt);
                return 1;
            }
            events = next;
        }
        events[*out_count].id = sqlite3_column_int(stmt, 0);
        strncpy(events[*out_count].title, (const char *)sqlite3_column_text(stmt, 1), sizeof(events[*out_count].title) - 1);
        events[*out_count].title[sizeof(events[*out_count].title) - 1] = '\0';
        strncpy(events[*out_count].description, (const char *)sqlite3_column_text(stmt, 2), sizeof(events[*out_count].description) - 1);
        events[*out_count].description[sizeof(events[*out_count].description) - 1] = '\0';
        strncpy(events[*out_count].date, (const char *)sqlite3_column_text(stmt, 3), sizeof(events[*out_count].date) - 1);
        events[*out_count].date[sizeof(events[*out_count].date) - 1] = '\0';
        (*out_count)++;
    }

    sqlite3_finalize(stmt);
    *out_events = events;
    return 0;
}

int query_student_by_id(sqlite3 *db, int student_id, Student *out_student) {
    if (!db || !out_student || student_id <= 0) {
        return 1;
    }
    const char *sql = "SELECT id, user_id, name, email, grade, absences, subject_status, unpaid_balance, timetable_hash FROM students WHERE id = ?;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare query_student_by_id: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_int(stmt, 1, student_id);
    rc = sqlite3_step(stmt);
    if (rc != SQLITE_ROW) {
        sqlite3_finalize(stmt);
        return 1;
    }
    out_student->id = sqlite3_column_int(stmt, 0);
    out_student->user_id = sqlite3_column_int(stmt, 1);
    strncpy(out_student->name, (const char *)sqlite3_column_text(stmt, 2), sizeof(out_student->name) - 1);
    out_student->name[sizeof(out_student->name) - 1] = '\0';
    strncpy(out_student->email, (const char *)sqlite3_column_text(stmt, 3), sizeof(out_student->email) - 1);
    out_student->email[sizeof(out_student->email) - 1] = '\0';
    out_student->grade = sqlite3_column_double(stmt, 4);
    out_student->absences = sqlite3_column_int(stmt, 5);
    strncpy(out_student->subject_status, (const char *)sqlite3_column_text(stmt, 6), sizeof(out_student->subject_status) - 1);
    out_student->subject_status[sizeof(out_student->subject_status) - 1] = '\0';
    out_student->unpaid_balance = sqlite3_column_double(stmt, 7);
    strncpy(out_student->timetable_hash, (const char *)sqlite3_column_text(stmt, 8), sizeof(out_student->timetable_hash) - 1);
    out_student->timetable_hash[sizeof(out_student->timetable_hash) - 1] = '\0';
    sqlite3_finalize(stmt);
    return 0;
}

int query_all_students(sqlite3 *db, Student **out_students, int *out_count) {
    if (!db || !out_students || !out_count) {
        return 1;
    }
    *out_students = NULL;
    *out_count = 0;
    const char *sql = "SELECT id, user_id, name, email, grade, absences, subject_status, unpaid_balance, timetable_hash FROM students ORDER BY name ASC;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare query_all_students: %s\n", sqlite3_errmsg(db));
        return 1;
    }

    int capacity = 4;
    Student *students = malloc(sizeof(Student) * capacity);
    if (!students) {
        sqlite3_finalize(stmt);
        return 1;
    }

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (*out_count >= capacity) {
            capacity *= 2;
            Student *next = realloc(students, sizeof(Student) * capacity);
            if (!next) {
                free(students);
                sqlite3_finalize(stmt);
                return 1;
            }
            students = next;
        }
        students[*out_count].id = sqlite3_column_int(stmt, 0);
        students[*out_count].user_id = sqlite3_column_int(stmt, 1);
        strncpy(students[*out_count].name, (const char *)sqlite3_column_text(stmt, 2), sizeof(students[*out_count].name) - 1);
        students[*out_count].name[sizeof(students[*out_count].name) - 1] = '\0';
        strncpy(students[*out_count].email, (const char *)sqlite3_column_text(stmt, 3), sizeof(students[*out_count].email) - 1);
        students[*out_count].email[sizeof(students[*out_count].email) - 1] = '\0';
        students[*out_count].grade = sqlite3_column_double(stmt, 4);
        students[*out_count].absences = sqlite3_column_int(stmt, 5);
        strncpy(students[*out_count].subject_status, (const char *)sqlite3_column_text(stmt, 6), sizeof(students[*out_count].subject_status) - 1);
        students[*out_count].subject_status[sizeof(students[*out_count].subject_status) - 1] = '\0';
        students[*out_count].unpaid_balance = sqlite3_column_double(stmt, 7);
        strncpy(students[*out_count].timetable_hash, (const char *)sqlite3_column_text(stmt, 8), sizeof(students[*out_count].timetable_hash) - 1);
        students[*out_count].timetable_hash[sizeof(students[*out_count].timetable_hash) - 1] = '\0';
        (*out_count)++;
    }

    sqlite3_finalize(stmt);
    *out_students = students;
    return 0;
}

void free_student_array(Student *students) {
    free(students);
}

void free_event_array(Event *events) {
    free(events);
}
