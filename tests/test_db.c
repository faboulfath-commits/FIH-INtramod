#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sqlite3.h>
#include "db.h"
#include "util.h"

int main(void) {
    const char *path = "data/test_project.db";

    assert(util_make_data_dir("data") == 1);

    sqlite3 *db = NULL;
    assert(db_open(path, &db) == 0);
    assert(db_init_schema(db) == 0);
    assert(db_add_note(db, "Test note 1") == 0);
    assert(db_add_note(db, "Test note 2") == 0);
    assert(db_list_notes(db) == 0);
    sqlite3_close(db);

    printf("Tests SQLite réussis.\n");
    return 0;
}
