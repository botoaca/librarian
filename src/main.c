#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curses.h>
#include "dbmanip.h"

void draw_menubar() {
    attron(A_REVERSE);
    mvprintw(0, 3, " [N]ew ");
    mvprintw(0, 12, " [O]pen ");
    mvprintw(0, 22, " Boo[k] ");
    mvprintw(0, 32, " Borrowe[r] ");
    mvprintw(0, COLS - 3 - 8, " [Q]uit ");
    mvprintw(0, COLS - 3 - 18, " [L]ist ");
    attroff(A_REVERSE);
}

void __UI__() {
    clear();
    box(stdscr, 0, 0);
    draw_menubar();
    refresh(); 
}

#define MAX_INPUT 256

char* popup_input(const char* title) {
    int width = 40;
    int height = 7;
    int starty = (LINES - height) / 2;
    int startx = (COLS - width) / 2;

    WINDOW* popup = newwin(height, width, starty, startx);
    box(popup, 0, 0);

    mvwprintw(popup, 1, (width - strlen(title)) / 2, "%s", title);

    mvwprintw(popup, 3, 2, "Input: ");
    wrefresh(popup);

    char* input = (char*)malloc(MAX_INPUT);
    memset(input, 0, MAX_INPUT);

    echo();
    curs_set(1);
    wgetnstr(popup, input, MAX_INPUT - 1);
    noecho();
    curs_set(0);

    delwin(popup);
    touchwin(stdscr);
    refresh();

    return input;
}

void book_dialogue(sqlite3* db) {
    int width = 50;
    int height = 10;
    int starty = (LINES - height) / 2;
    int startx = (COLS - width) / 2;

    WINDOW* popup = newwin(height, width, starty, startx);
    box(popup, 0, 0);

    mvwprintw(popup, 1, 2, "Book Dialogue:");
    mvwprintw(popup, 3, 2, "(up) Insert book");
    mvwprintw(popup, 4, 2, "(down) Show book history");
    mvwprintw(popup, 5, 2, "(left) Borrow book");
    mvwprintw(popup, 6, 2, "(right) Return book");
    mvwprintw(popup, 8, 2, "(a) Show currently borrowed books");
    wrefresh(popup);

    keypad(popup, TRUE);
    int choice = wgetch(popup);

    delwin(popup);
    touchwin(stdscr);
    refresh();

    if (choice == KEY_UP) {
        char* title = popup_input("Book Title");
        char* author = popup_input("Book Author");
        char* year_str = popup_input("Book Year");
        int year = atoi(year_str);
        char* language = popup_input("Book Language");
        char* isbn = popup_input("Book ISBN");

        char* msg = insert_book(db, title, author, year, language, isbn);
        mvprintw(LINES - 2, 2, "%s", msg);
        refresh();

        free(title);
        free(author);
        free(year_str);
        free(language);
        free(isbn);
        free(msg);
    } else if (choice == KEY_DOWN) {
        char* title = popup_input("Book Title");
        char* history = show_book_history(db, title);
        __UI__();
        mvprintw(2, 2, "%s", history);
        refresh();
        free(title);
        free(history);
    } else if (choice == KEY_LEFT) {
        char* book_id_str = popup_input("Book ID");
        char* borrower_id_str = popup_input("Borrower ID");
        char* date_borrowed = popup_input("Date Borrowed (YYYY-MM-DD)");

        int book_id = atoi(book_id_str);
        int borrower_id = atoi(borrower_id_str);

        char* msg = borrow_book(db, book_id, borrower_id, date_borrowed);
        mvprintw(LINES - 2, 2, "%s", msg);
        refresh();

        free(book_id_str);
        free(borrower_id_str);
        free(date_borrowed);
        free(msg);
    } else if (choice == KEY_RIGHT) {
        char* borrow_id_str = popup_input("Borrow ID");
        char* date_returned = popup_input("Date Returned (YYYY-MM-DD)");

        int borrow_id = atoi(borrow_id_str);

        char* msg = return_book(db, borrow_id, date_returned);
        mvprintw(LINES - 2, 2, "%s", msg);
        refresh();

        free(borrow_id_str);
        free(date_returned);
        free(msg);
    } else if (choice == 'a' || choice == 'A') {
        char* borrowed_books = show_currently_borrowed(db);
        mvprintw(2, 2, "%s", borrowed_books);
        refresh();
        free(borrowed_books);
    }
}

void borrower_dialogue(sqlite3* db) {
    int width = 50;
    int height = 7;
    int starty = (LINES - height) / 2;
    int startx = (COLS - width) / 2;

    WINDOW* popup = newwin(height, width, starty, startx);
    box(popup, 0, 0);

    mvwprintw(popup, 1, 2, "Borrower Dialogue:");
    mvwprintw(popup, 3, 2, "(up) Insert borrower");
    mvwprintw(popup, 4, 2, "(down) Show borrower history");
    mvwprintw(popup, 5, 2, "(left) Show all borrowers");
    wrefresh(popup);

    keypad(popup, TRUE);
    int choice = wgetch(popup);

    delwin(popup);
    touchwin(stdscr);
    refresh();

    if (choice == KEY_UP) {
        char* name = popup_input("Borrower Name");
        char* msg = insert_borrower(db, name);
        mvprintw(LINES - 2, 2, "%s", msg);
        refresh();
        free(name);
        free(msg);
    } else if (choice == KEY_DOWN) {
        char* name = popup_input("Borrower Name");
        char* history = show_borrower_history(db, name);
        __UI__();
        mvprintw(2, 2, "%s", history);
        refresh();
        free(name);
        free(history);
    } else if (choice == KEY_LEFT) {
        char* all_borrowers = show_all_borrowers(db);
        __UI__();
        mvprintw(2, 2, "%s", all_borrowers);
        refresh();
        free(all_borrowers);
    }
}


int main() {
    sqlite3* db = NULL;

    initscr();
    cbreak();
    keypad(stdscr, TRUE);
    noecho();
    curs_set(0);

    __UI__();

    int ch;
    while ((ch = getch()) != 'q') {
        if (ch == 'n' || ch == 'N') {
        __UI__();
        char* filename = popup_input("New Database");
        strcat(filename, ".db");

        char* msg = create_database(filename, &db);
        mvprintw(LINES - 2, 2, "%s", msg);
        free(msg);

        if (db) {
            char* msg2 = create_tables(db);
            mvprintw(LINES - 3, 2, "%s", msg2);
            free(msg2);
        }

        free(filename);
        refresh();
        } else if (ch == 'o' || ch == 'O') {
            __UI__();
            char* filename = popup_input("Open Database");
            strcat(filename, ".db");

            char* msg = open_database_existing(filename, &db);
            mvprintw(LINES - 2, 2, "%s", msg);
            free(msg);

            if (db) {
                char* books = show_books_full(db);
                mvprintw(2, 2, "%s", books);
                free(books);
            }

            free(filename);
            refresh();
        } else if (ch == 'k' || ch == 'K') {
            __UI__();
            book_dialogue(db);
        } else if (ch == 'r' || ch == 'R') {
            __UI__();
            borrower_dialogue(db);
        } else if (ch == 'l' || ch == 'L') {
            __UI__();
            char* books = show_books_full(db);
            mvprintw(2, 2, "%s", books);
            free(books);
            refresh();
        }
    }

    endwin();
    return 0;
}
