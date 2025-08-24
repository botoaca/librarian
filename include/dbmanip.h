#ifndef DBMANIP_H
#define DBMANIP_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

char* open_database_existing(const char* filename, sqlite3** db);
char* create_database(const char* filename, sqlite3** db);
char* create_tables(sqlite3* db);

char* insert_book(sqlite3* db, const char* title, const char* author, int year,
                  const char* language, const char* isbn);

char* insert_borrower(sqlite3* db, const char* name);
char* show_all_borrowers(sqlite3* db);

char* borrow_book(sqlite3* db, int book_id, int borrower_id, const char* date_borrowed);
char* return_book(sqlite3* db, int borrow_id, const char* date_returned);

char* show_borrower_history(sqlite3* db, const char* name);
char* show_book_history(sqlite3* db, const char* title);
char* show_currently_borrowed(sqlite3* db);

char* show_books_full(sqlite3* db);

#endif // DBMANIP_H
