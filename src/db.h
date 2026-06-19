#ifndef DB_H
#define DB_H

#include <sqlite3.h>
#include <stddef.h>

typedef enum {
    ROLE_ADMIN,
    ROLE_STUDENT
} UserRole;

typedef struct {
    int id;
    char name[100];
    char email[120];
    char photo_path[150];
    double grade;
    int absences;
    char subject_status[20];
    double unpaid_balance;
} Student;

typedef struct {
    int id;
    char title[120];
    char date[20];
} Event;

int db_open(const char *path, sqlite3 **db_out);
int db_init_database(sqlite3 *db);
int db_check_login(sqlite3 *db, const char *username, const char *password, char *out_role, size_t role_size);
int db_add_student(sqlite3 *db, const Student *student);
int db_update_student_records(sqlite3 *db, int id, int absences, const char *subject_status, double unpaid_balance);
int db_delete_student(sqlite3 *db, int id);
int db_get_all_students(sqlite3 *db, Student **students, int *count);
int db_get_student_by_name(sqlite3 *db, const char *name, Student *out_student);
int db_get_student_by_email(sqlite3 *db, const char *email, Student *out_student);
int db_add_event(sqlite3 *db, const Event *event);
int db_get_events(sqlite3 *db, Event **events, int *count);
void db_free_students(Student *students);
void db_free_events(Event *events);

#endif // DB_H
