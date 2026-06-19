#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "db.h"

static int execute_sql(sqlite3 *db, const char *sql) {
    char *errmsg = NULL;
    int rc = sqlite3_exec(db, sql, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite error: %s\n", errmsg);
        sqlite3_free(errmsg);
        return 1;
    }
    return 0;
}

int db_open(const char *path, sqlite3 **db_out) {
    if (sqlite3_open_v2(path, db_out, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL) != SQLITE_OK) {
        fprintf(stderr, "SQLite open failed: %s\n", sqlite3_errmsg(*db_out));
        return 1;
    }
    if (execute_sql(*db_out, "PRAGMA foreign_keys = ON;") != 0) {
        sqlite3_close(*db_out);
        return 1;
    }
    return 0;
}

int db_init_database(sqlite3 *db) {
    const char *sql_users =
        "CREATE TABLE IF NOT EXISTS users ("
        "username TEXT PRIMARY KEY,"
        "password TEXT NOT NULL,"
        "role TEXT NOT NULL CHECK(role IN ('admin','student'))"
        ");";

    const char *sql_students =
        "CREATE TABLE IF NOT EXISTS students ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT NOT NULL,"
        "email TEXT NOT NULL UNIQUE,"
        "photo_path TEXT NOT NULL,"
        "grade REAL NOT NULL,"
        "absences INTEGER NOT NULL,"
        "subject_status TEXT NOT NULL CHECK(subject_status IN ('Validé','Rattrapage')),"
        "unpaid_balance REAL NOT NULL"
        ");";

    const char *sql_events =
        "CREATE TABLE IF NOT EXISTS events ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "title TEXT NOT NULL,"
        "date TEXT NOT NULL,"
        "UNIQUE(title, date)"
        ");";

    if (execute_sql(db, sql_users) != 0) return 1;
    if (execute_sql(db, sql_students) != 0) return 1;
    if (execute_sql(db, sql_events) != 0) return 1;
    return 0;
}

int db_check_login(sqlite3 *db, const char *username, const char *password, char *out_role, size_t role_size) {
    const char *sql = "SELECT role FROM users WHERE username = ? AND password = ? LIMIT 1;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare failed: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, password, -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        const unsigned char *role = sqlite3_column_text(stmt, 0);
        if (role) {
            strncpy(out_role, (const char *)role, role_size - 1);
            out_role[role_size - 1] = '\0';
            sqlite3_finalize(stmt);
            return 0;
        }
    }

    sqlite3_finalize(stmt);
    return 1;
}

static int db_bind_student(sqlite3_stmt *stmt, const Student *student) {
    sqlite3_bind_text(stmt, 1, student->name, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, student->email, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, student->photo_path, -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 4, student->grade);
    sqlite3_bind_int(stmt, 5, student->absences);
    sqlite3_bind_text(stmt, 6, student->subject_status, -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 7, student->unpaid_balance);
    return 0;
}

int db_add_student(sqlite3 *db, const Student *student) {
    const char *sql = "INSERT OR IGNORE INTO students (name, email, photo_path, grade, absences, subject_status, unpaid_balance) VALUES (?, ?, ?, ?, ?, ?, ?);";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare failed: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    db_bind_student(stmt, student);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "SQLite step failed: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    return 0;
}

int db_update_student_records(sqlite3 *db, int id, int absences, const char *subject_status, double unpaid_balance) {
    const char *sql = "UPDATE students SET absences = ?, subject_status = ?, unpaid_balance = ? WHERE id = ?;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare failed: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_int(stmt, 1, absences);
    sqlite3_bind_text(stmt, 2, subject_status, -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 3, unpaid_balance);
    sqlite3_bind_int(stmt, 4, id);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "SQLite step failed: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    return sqlite3_changes(db) > 0 ? 0 : 1;
}

int db_delete_student(sqlite3 *db, int id) {
    const char *sql = "DELETE FROM students WHERE id = ?;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare failed: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_int(stmt, 1, id);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "SQLite step failed: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    return sqlite3_changes(db) > 0 ? 0 : 1;
}

int db_get_all_students(sqlite3 *db, Student **students, int *count) {
    const char *sql = "SELECT id, name, email, photo_path, grade, absences, subject_status, unpaid_balance FROM students ORDER BY id;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare failed: %s\n", sqlite3_errmsg(db));
        return 1;
    }

    Student *list = NULL;
    int capacity = 0;
    int total = 0;

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (total >= capacity) {
            int new_capacity = capacity == 0 ? 8 : capacity * 2;
            Student *temp = realloc(list, sizeof(Student) * new_capacity);
            if (!temp) {
                fprintf(stderr, "Mémoire insuffisante\n");
                sqlite3_finalize(stmt);
                free(list);
                return 1;
            }
            list = temp;
            capacity = new_capacity;
        }

        Student *s = &list[total++];
        s->id = sqlite3_column_int(stmt, 0);
        strncpy(s->name, (const char *)sqlite3_column_text(stmt, 1), sizeof(s->name) - 1);
        s->name[sizeof(s->name) - 1] = '\0';
        strncpy(s->email, (const char *)sqlite3_column_text(stmt, 2), sizeof(s->email) - 1);
        s->email[sizeof(s->email) - 1] = '\0';
        strncpy(s->photo_path, (const char *)sqlite3_column_text(stmt, 3), sizeof(s->photo_path) - 1);
        s->photo_path[sizeof(s->photo_path) - 1] = '\0';
        s->grade = sqlite3_column_double(stmt, 4);
        s->absences = sqlite3_column_int(stmt, 5);
        strncpy(s->subject_status, (const char *)sqlite3_column_text(stmt, 6), sizeof(s->subject_status) - 1);
        s->subject_status[sizeof(s->subject_status) - 1] = '\0';
        s->unpaid_balance = sqlite3_column_double(stmt, 7);
    }

    if (rc != SQLITE_DONE) {
        fprintf(stderr, "SQLite step failed: %s\n", sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        free(list);
        return 1;
    }

    sqlite3_finalize(stmt);
    *students = list;
    *count = total;
    return 0;
}

int db_get_student_by_name(sqlite3 *db, const char *name, Student *out_student) {
    const char *sql = "SELECT id, name, email, photo_path, grade, absences, subject_status, unpaid_balance FROM students WHERE name = ? LIMIT 1;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare failed: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_text(stmt, 1, name, -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        out_student->id = sqlite3_column_int(stmt, 0);
        strncpy(out_student->name, (const char *)sqlite3_column_text(stmt, 1), sizeof(out_student->name) - 1);
        out_student->name[sizeof(out_student->name) - 1] = '\0';
        strncpy(out_student->email, (const char *)sqlite3_column_text(stmt, 2), sizeof(out_student->email) - 1);
        out_student->email[sizeof(out_student->email) - 1] = '\0';
        strncpy(out_student->photo_path, (const char *)sqlite3_column_text(stmt, 3), sizeof(out_student->photo_path) - 1);
        out_student->photo_path[sizeof(out_student->photo_path) - 1] = '\0';
        out_student->grade = sqlite3_column_double(stmt, 4);
        out_student->absences = sqlite3_column_int(stmt, 5);
        strncpy(out_student->subject_status, (const char *)sqlite3_column_text(stmt, 6), sizeof(out_student->subject_status) - 1);
        out_student->subject_status[sizeof(out_student->subject_status) - 1] = '\0';
        out_student->unpaid_balance = sqlite3_column_double(stmt, 7);
        sqlite3_finalize(stmt);
        return 0;
    }

    sqlite3_finalize(stmt);
    return 1;
}

int db_get_student_by_email(sqlite3 *db, const char *email, Student *out_student) {
    const char *sql = "SELECT id, name, email, photo_path, grade, absences, subject_status, unpaid_balance FROM students WHERE email = ? LIMIT 1;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare failed: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_text(stmt, 1, email, -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        out_student->id = sqlite3_column_int(stmt, 0);
        strncpy(out_student->name, (const char *)sqlite3_column_text(stmt, 1), sizeof(out_student->name) - 1);
        out_student->name[sizeof(out_student->name) - 1] = '\0';
        strncpy(out_student->email, (const char *)sqlite3_column_text(stmt, 2), sizeof(out_student->email) - 1);
        out_student->email[sizeof(out_student->email) - 1] = '\0';
        strncpy(out_student->photo_path, (const char *)sqlite3_column_text(stmt, 3), sizeof(out_student->photo_path) - 1);
        out_student->photo_path[sizeof(out_student->photo_path) - 1] = '\0';
        out_student->grade = sqlite3_column_double(stmt, 4);
        out_student->absences = sqlite3_column_int(stmt, 5);
        strncpy(out_student->subject_status, (const char *)sqlite3_column_text(stmt, 6), sizeof(out_student->subject_status) - 1);
        out_student->subject_status[sizeof(out_student->subject_status) - 1] = '\0';
        out_student->unpaid_balance = sqlite3_column_double(stmt, 7);
        sqlite3_finalize(stmt);
        return 0;
    }

    sqlite3_finalize(stmt);
    return 1;
}

int db_add_event(sqlite3 *db, const Event *event) {
    const char *sql = "INSERT OR IGNORE INTO events (title, date) VALUES (?, ?);";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare failed: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    sqlite3_bind_text(stmt, 1, event->title, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, event->date, -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "SQLite step failed: %s\n", sqlite3_errmsg(db));
        return 1;
    }
    return 0;
}

int db_get_events(sqlite3 *db, Event **events, int *count) {
    const char *sql = "SELECT id, title, date FROM events ORDER BY id;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "SQLite prepare failed: %s\n", sqlite3_errmsg(db));
        return 1;
    }

    Event *list = NULL;
    int capacity = 0;
    int total = 0;

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (total >= capacity) {
            int new_capacity = capacity == 0 ? 8 : capacity * 2;
            Event *temp = realloc(list, sizeof(Event) * new_capacity);
            if (!temp) {
                fprintf(stderr, "Mémoire insuffisante\n");
                sqlite3_finalize(stmt);
                free(list);
                return 1;
            }
            list = temp;
            capacity = new_capacity;
        }

        Event *e = &list[total++];
        e->id = sqlite3_column_int(stmt, 0);
        strncpy(e->title, (const char *)sqlite3_column_text(stmt, 1), sizeof(e->title) - 1);
        e->title[sizeof(e->title) - 1] = '\0';
        strncpy(e->date, (const char *)sqlite3_column_text(stmt, 2), sizeof(e->date) - 1);
        e->date[sizeof(e->date) - 1] = '\0';
    }

    if (rc != SQLITE_DONE) {
        fprintf(stderr, "SQLite step failed: %s\n", sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        free(list);
        return 1;
    }

    sqlite3_finalize(stmt);
    *events = list;
    *count = total;
    return 0;
}

void db_free_students(Student *students) {
    free(students);
}

void db_free_events(Event *events) {
    free(events);
}
