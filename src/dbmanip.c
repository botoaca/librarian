#include "dbmanip.h"

char* open_database_existing(const char* filename, sqlite3** db) {
    int rc = sqlite3_open_v2(filename, db, SQLITE_OPEN_READWRITE, NULL);
    char* msg;
    if (rc != SQLITE_OK) {
        asprintf(&msg, "Can't open database: %s [:: %d]",
                 *db ? sqlite3_errmsg(*db) : "NULL DB", rc);
        if (*db) {
            sqlite3_close(*db);
            *db = NULL;
        }
    } else {
        asprintf(&msg, "Database opened successfully [:: %d]", rc);
    }
    return msg;
}

char* create_database(const char* filename, sqlite3** db) {
    int rc = sqlite3_open_v2(filename, db,
                             SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE,
                             NULL);
    char* msg;
    if (rc != SQLITE_OK) {
        asprintf(&msg, "Can't create/open database: %s [:: %d]",
                 *db ? sqlite3_errmsg(*db) : "NULL DB", rc);
        if (*db) {
            sqlite3_close(*db);
            *db = NULL;
        }
    } else {
        asprintf(&msg, "Database created/opened successfully [:: %d]", rc);
    }
    return msg;
}

char* create_tables(sqlite3* db) {
    const char* sql =
        "CREATE TABLE IF NOT EXISTS books ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "title TEXT NOT NULL,"
        "author TEXT NOT NULL,"
        "year INTEGER,"
        "language TEXT,"
        "isbn TEXT);"

        "CREATE TABLE IF NOT EXISTS borrowers ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT NOT NULL);"

        "CREATE TABLE IF NOT EXISTS borrow_history ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "book_id INTEGER NOT NULL,"
        "borrower_id INTEGER NOT NULL,"
        "date_borrowed DATE NOT NULL,"
        "date_returned DATE,"
        "FOREIGN KEY(book_id) REFERENCES books(id),"
        "FOREIGN KEY(borrower_id) REFERENCES borrowers(id));";

    char* errMsg = 0;
    int rc = sqlite3_exec(db, sql, 0, 0, &errMsg);
    char* msg;
    if (rc != SQLITE_OK) {
        asprintf(&msg, "SQL error: %s [:: %d]", errMsg, rc);
        sqlite3_free(errMsg);
    } else {
        asprintf(&msg, "Tables created or verified successfully [:: %d]", rc);
    }
    return msg;
}

char* insert_book(sqlite3* db, const char* title, const char* author, int year,
                  const char* language, const char* isbn) {
    const char* sql = "INSERT INTO books (title, author, year, language, isbn) VALUES (?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        char* msg;
        asprintf(&msg, "Failed to prepare insert_book statement [:: %d]", rc);
        return msg;
    }

    sqlite3_bind_text(stmt, 1, title, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, author, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 3, year);
    sqlite3_bind_text(stmt, 4, language, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, isbn, -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    char* msg;
    if (rc == SQLITE_DONE) {
        asprintf(&msg, "Book inserted successfully [:: %d]", SQLITE_OK);
    } else {
        asprintf(&msg, "Failed to insert book [:: %d]", rc);
    }
    return msg;
}

char* insert_borrower(sqlite3* db, const char* name) {
    const char* sql = "INSERT INTO borrowers (name) VALUES (?);";
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        char* msg;
        asprintf(&msg, "Failed to prepare insert_borrower statement [:: %d]", rc);
        return msg;
    }

    sqlite3_bind_text(stmt, 1, name, -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    char* msg;
    if (rc == SQLITE_DONE) {
        asprintf(&msg, "Borrower inserted successfully [:: %d]", SQLITE_OK);
    } else {
        asprintf(&msg, "Failed to insert borrower [:: %d]", rc);
    }
    return msg;
}

char* show_all_borrowers(sqlite3* db) {
    const char* sql = "SELECT id, name FROM borrowers ORDER BY id;";

    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        char* msg;
        asprintf(&msg, "Error preparing statement: %s [:: %d]", sqlite3_errmsg(db), rc);
        return msg;
    }

    size_t bufsize = 1024;
    char* result = (char*)malloc(bufsize);
    if (!result) return NULL;
    strcpy(result, "All Borrowers:\n");

    int found = 0;
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        found = 1;
        int id = sqlite3_column_int(stmt, 0);
        const char* name = (const char*)sqlite3_column_text(stmt, 1);

        char line[256];
        snprintf(line, sizeof(line), " [%d] %s\n", id, name);

        if (strlen(result) + strlen(line) + 1 > bufsize) {
            bufsize *= 2;
            result = realloc(result, bufsize);
        }
        strcat(result, line);
    }

    sqlite3_finalize(stmt);

    if (!found) {
        strcat(result, " (no borrowers found)\n");
    }

    return result;
}

char* borrow_book(sqlite3* db, int book_id, int borrower_id, const char* date_borrowed) {
    const char* sql = "INSERT INTO borrow_history (book_id, borrower_id, date_borrowed) VALUES (?, ?, ?);";
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        char* msg;
        asprintf(&msg, "Failed to prepare borrow_book statement [:: %d]", rc);
        return msg;
    }

    sqlite3_bind_int(stmt, 1, book_id);
    sqlite3_bind_int(stmt, 2, borrower_id);
    sqlite3_bind_text(stmt, 3, date_borrowed, -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    char* msg;
    if (rc == SQLITE_DONE) {
        asprintf(&msg, "Borrow recorded successfully [:: %d]", SQLITE_OK);
    } else {
        asprintf(&msg, "Failed to record borrow [:: %d]", rc);
    }
    return msg;
}

char* return_book(sqlite3* db, int borrow_id, const char* date_returned) {
    const char* sql = "UPDATE borrow_history SET date_returned = ? WHERE id = ?;";
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        char* msg;
        asprintf(&msg, "Failed to prepare return_book statement [:: %d]", rc);
        return msg;
    }

    sqlite3_bind_text(stmt, 1, date_returned, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, borrow_id);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    char* msg;
    if (rc == SQLITE_DONE) {
        asprintf(&msg, "Book returned successfully [:: %d]", SQLITE_OK);
    } else {
        asprintf(&msg, "Failed to record return [:: %d]", rc);
    }
    return msg;
}

char* show_borrower_history(sqlite3* db, const char* name) {
    const char* sql =
        "SELECT b.title, h.date_borrowed, h.date_returned "
        "FROM borrow_history h "
        "JOIN books b ON b.id = h.book_id "
        "JOIN borrowers br ON br.id = h.borrower_id "
        "WHERE br.name = ? COLLATE NOCASE;";

    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        char* msg;
        asprintf(&msg, "Error preparing statement: %s [:: %d]", sqlite3_errmsg(db), rc);
        return msg;
    }

    sqlite3_bind_text(stmt, 1, name, -1, SQLITE_TRANSIENT);

    size_t bufsize = 1024;
    char* result = (char*)malloc(bufsize);
    if (!result) return NULL;
    snprintf(result, bufsize, "Borrowing history for %s:\n", name);

    int found = 0;
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        found = 1;
        char line[256];
        const char* title = (const char*)sqlite3_column_text(stmt, 0);
        const char* borrowed = (const char*)sqlite3_column_text(stmt, 1);
        const char* returned = (const char*)sqlite3_column_text(stmt, 2);

        snprintf(line, sizeof(line), " - %s | Borrowed: %s | Returned: %s\n",
                 title, borrowed, returned ? returned : "NOT RETURNED");

        if (strlen(result) + strlen(line) + 1 > bufsize) {
            bufsize *= 2;
            result = realloc(result, bufsize);
        }
        strcat(result, line);
    }

    sqlite3_finalize(stmt);

    if (!found) {
        strcat(result, " (no records found)\n");
    }

    return result;
}

char* show_book_history(sqlite3* db, const char* title) {
    const char* sql =
        "SELECT br.name, h.date_borrowed, h.date_returned "
        "FROM borrow_history h "
        "JOIN books b ON b.id = h.book_id "
        "JOIN borrowers br ON br.id = h.borrower_id "
        "WHERE b.title = ?;";

    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) return strdup("Error preparing statement [:: -1]\n");

    sqlite3_bind_text(stmt, 1, title, -1, SQLITE_TRANSIENT);

    size_t bufsize = 1024;
    char* result = (char*)malloc(bufsize);
    if (!result) return NULL;
    snprintf(result, bufsize, "Borrowing history for book: %s\n", title);

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        char line[256];
        const char* borrower = (const char*)sqlite3_column_text(stmt, 0);
        const char* borrowed = (const char*)sqlite3_column_text(stmt, 1);
        const char* returned = (const char*)sqlite3_column_text(stmt, 2);

        snprintf(line, sizeof(line), " - Borrower: %s | Borrowed: %s | Returned: %s\n",
                 borrower, borrowed, returned ? returned : "NOT RETURNED");

        if (strlen(result) + strlen(line) + 1 > bufsize) {
            bufsize *= 2;
            result = realloc(result, bufsize);
        }
        strcat(result, line);
    }

    sqlite3_finalize(stmt);
    return result;
}

char* show_currently_borrowed(sqlite3* db) {
    const char* sql =
        "SELECT h.id, b.title, br.name, h.date_borrowed "
        "FROM borrow_history h "
        "JOIN books b ON b.id = h.book_id "
        "JOIN borrowers br ON br.id = h.borrower_id "
        "WHERE h.date_returned IS NULL "
        "ORDER BY h.date_borrowed DESC;";

    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        char* msg;
        asprintf(&msg, "Error preparing statement: %s [:: %d]", sqlite3_errmsg(db), rc);
        return msg;
    }

    size_t bufsize = 2048;
    char* result = (char*)malloc(bufsize);
    if (!result) return NULL;
    strcpy(result, "Currently Borrowed Books:\n");

    int found = 0;
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        found = 1;
        int borrow_id = sqlite3_column_int(stmt, 0);
        const char* title = (const char*)sqlite3_column_text(stmt, 1);
        const char* borrower = (const char*)sqlite3_column_text(stmt, 2);
        const char* borrowed_date = (const char*)sqlite3_column_text(stmt, 3);

        char line[512];
        snprintf(line, sizeof(line),
                 " Borrow ID [%d] | %s | Borrower: %s | Borrowed: %s\n",
                 borrow_id, title, borrower, borrowed_date);

        if (strlen(result) + strlen(line) + 1 > bufsize) {
            bufsize *= 2;
            result = realloc(result, bufsize);
        }
        strcat(result, line);
    }

    sqlite3_finalize(stmt);

    if (!found) {
        strcat(result, " (no books currently borrowed)\n");
    }

    return result;
}

char* show_books_full(sqlite3* db) {
    const char* sql =
        "SELECT b.id, b.title, b.author, b.year, b.language, b.isbn, "
        "       h.id as borrow_id, br.name, h.date_borrowed "
        "FROM books b "
        "LEFT JOIN borrow_history h ON b.id = h.book_id AND h.date_returned IS NULL "
        "LEFT JOIN borrowers br ON br.id = h.borrower_id "
        "ORDER BY b.id;";

    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        char* msg;
        asprintf(&msg, "Error preparing full book listing: %s [:: %d]", sqlite3_errmsg(db), rc);
        return msg;
    }

    size_t bufsize = 2048;
    char* result = (char*)malloc(bufsize);
    if (!result) return NULL;
    strcpy(result, "Full Book Listing:\n");

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        const char* title = (const char*)sqlite3_column_text(stmt, 1);
        const char* author = (const char*)sqlite3_column_text(stmt, 2);
        int year = sqlite3_column_int(stmt, 3);
        const char* language = (const char*)sqlite3_column_text(stmt, 4);
        const char* isbn = (const char*)sqlite3_column_text(stmt, 5);
        int borrow_id = sqlite3_column_type(stmt, 6) == SQLITE_NULL ? -1 : sqlite3_column_int(stmt, 6);
        const char* borrower = (const char*)sqlite3_column_text(stmt, 7);
        const char* borrowed_date = (const char*)sqlite3_column_text(stmt, 8);

        char line[512];
        if (borrow_id == -1) {
            snprintf(line, sizeof(line),
                     " [%d] %s | %s | %d | %s | %s | AVAILABLE\n",
                     id, title, author, year, language ? language : "-", isbn ? isbn : "-");
        } else {
            snprintf(line, sizeof(line),
                     " [%d] %s | %s | %d | %s | %s | Borrowed [ID:%d] by %s on %s\n",
                     id, title, author, year, language ? language : "-", isbn ? isbn : "-",
                     borrow_id, borrower ? borrower : "Unknown", borrowed_date ? borrowed_date : "?");
        }

        if (strlen(result) + strlen(line) + 1 > bufsize) {
            bufsize *= 2;
            result = realloc(result, bufsize);
        }
        strcat(result, line);
    }

    sqlite3_finalize(stmt);
    return result;
}