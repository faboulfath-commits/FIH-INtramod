#ifndef DATABASE_H
#define DATABASE_H

#include <stddef.h>
#include <sqlite3.h>

typedef struct {
    int id;
    char username[64];
    char password[64];
    char role[16];
} User;

typedef struct {
    int id;
    int user_id;
    char name[128];
    char email[128];
    double grade;
    int absences;
    char subject_status[20];
    double unpaid_balance;
    char timetable_hash[100];
} Student;

typedef struct {
    int id;
    char title[128];
    char description[256];
    char date[32];
} Event;

int init_database(sqlite3 *db);
int verify_user_login(sqlite3 *db, const char *username, const char *password, char *out_role, size_t role_size, int *out_student_id);
int admin_add_student(sqlite3 *db, const Student *student, int *out_student_id);
int admin_delete_student(sqlite3 *db, int student_id);
int prof_update_grades_and_absences(sqlite3 *db, int student_id, double new_grade, int new_absences);
int admin_update_payment(sqlite3 *db, int student_id, double new_balance);
int query_events(sqlite3 *db, Event **out_events, int *out_count);
int query_student_by_id(sqlite3 *db, int student_id, Student *out_student);
int query_all_students(sqlite3 *db, Student **out_students, int *out_count);
void free_student_array(Student *students);
void free_event_array(Event *events);

#endif // DATABASE_H
