#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define DB_FILENAME "library_db.txt"
#define LINE_BUF 512
#define STRLEN 128

typedef struct {
    int id;
    char* title;
    char* author;
    int available;
    char* borrower;
    char* return_date;
} Book;

char* strdup_safe(const char* s) {
    if (!s) return NULL;
    char* p = (char*)malloc(strlen(s) + 1);
    if (p) strcpy_s(p, strlen(s) + 1, s);
    return p;
}

int strcasestr_contains(const char* hay, const char* needle) {
    if (!hay || !needle) return 0;
    size_t hn = strlen(hay), nn = strlen(needle);
    if (nn == 0) return 1;

    for (size_t i = 0; i + nn <= hn; ++i) {
        size_t j = 0;
        for (; j < nn; ++j) {
            if (tolower(hay[i + j]) != tolower(needle[j])) break;
        }
        if (j == nn) return 1;
    }
    return 0;
}

int load_books(Book** books_ptr, size_t* count_ptr) {
    FILE* f = fopen(DB_FILENAME, "r");
    if (!f) {
        *books_ptr = NULL;
        *count_ptr = 0;
        return 0;
    }

    size_t capacity = 8;
    size_t count = 0;
    Book* arr = (Book*)malloc(capacity * sizeof(Book));
    char line[LINE_BUF];

    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (strlen(line) == 0) continue;

        char* nextToken = NULL;
        char* token = strtok_s(line, "|", &nextToken);
        if (!token) continue;

        int id = atoi(token);

        char* title = strtok_s(NULL, "|", &nextToken);
        if (!title) title = "";

        char* author = strtok_s(NULL, "|", &nextToken);
        if (!author) author = "";

        char* availStr = strtok_s(NULL, "|", &nextToken);
        int available = availStr ? atoi(availStr) : 1;

        char* borrower = strtok_s(NULL, "|", &nextToken);
        if (!borrower) borrower = "";

        char* return_date = strtok_s(NULL, "|", &nextToken);
        if (!return_date) return_date = "";

        if (count >= capacity) {
            capacity *= 2;
            Book* n = realloc(arr, capacity * sizeof(Book));
            if (!n) {
                fclose(f);
                return -1;
            }
            arr = n;
        }

        arr[count].id = id;
        arr[count].title = strdup_safe(title);
        arr[count].author = strdup_safe(author);
        arr[count].available = available;
        arr[count].borrower = strdup_safe(borrower);
        arr[count].return_date = strdup_safe(return_date);

        count++;
    }

    fclose(f);
    *books_ptr = arr;
    *count_ptr = count;
    return 0;
}

int save_books(Book* books, size_t count) {
    FILE* f = fopen(DB_FILENAME, "w");
    if (!f) return -1;

    for (size_t i = 0; i < count; i++) {
        fprintf(f, "%d|%s|%s|%d|%s|%s\n",
            books[i].id,
            books[i].title,
            books[i].author,
            books[i].available,
            books[i].borrower,
            books[i].return_date);
    }

    fclose(f);
    return 0;
}

int find_index_by_id(Book* books, size_t count, int id) {
    for (size_t i = 0; i < count; i++) {
        if (books[i].id == id) return (int)i;
    }
    return -1;
}

void display_all(Book* books, size_t count) {
    if (count == 0) {
        printf("No books in library.\n");
        return;
    }

    printf("\n=== Book List (%zu books) ===\n", count);
    for (size_t i = 0; i < count; i++) {
        printf("%d: %s by %s — %s\n",
            books[i].id,
            books[i].title,
            books[i].author,
            books[i].available ? "Available" : "Borrowed");
    }
}

int add_book(Book** books_ptr, size_t* count_ptr) {
    int id;
    printf("Enter book ID: ");
    scanf_s("%d", &id);
    while (getchar() != '\n');

    Book* books = *books_ptr;
    size_t count = *count_ptr;

    if (find_index_by_id(books, count, id) != -1) {
        printf("Book ID already exists.\n");
        return -1;
    }

    char title[STRLEN], author[STRLEN];

    printf("Enter title: ");
    fgets(title, STRLEN, stdin);
    title[strcspn(title, "\n")] = 0;

    printf("Enter author: ");
    fgets(author, STRLEN, stdin);
    author[strcspn(author, "\n")] = 0;

    Book* newArr = realloc(books, (count + 1) * sizeof(Book));
    if (!newArr) return -1;
    books = newArr;

    books[count].id = id;
    books[count].title = strdup_safe(title);
    books[count].author = strdup_safe(author);
    books[count].available = 1;
    books[count].borrower = strdup_safe("");
    books[count].return_date = strdup_safe("");

    *books_ptr = books;
    *count_ptr = count + 1;

    save_books(books, *count_ptr);
    printf("Book added successfully!\n");
    return 0;
}

void borrow_book(Book* books, size_t count) {
    int id;
    printf("Enter book ID to borrow: ");
    scanf_s("%d", &id);
    while (getchar() != '\n');

    int idx = find_index_by_id(books, count, id);
    if (idx == -1) {
        printf("Book not found.\n");
        return;
    }

    if (!books[idx].available) {
        printf("Book already borrowed.\n");
        return;
    }

    char borrower[STRLEN], date[STRLEN];

    printf("Borrower name: ");
    fgets(borrower, STRLEN, stdin);
    borrower[strcspn(borrower, "\n")] = 0;

    printf("Return date (YYYY-MM-DD): ");
    fgets(date, STRLEN, stdin);
    date[strcspn(date, "\n")] = 0;

    free(books[idx].borrower);
    free(books[idx].return_date);

    books[idx].borrower = strdup_safe(borrower);
    books[idx].return_date = strdup_safe(date);
    books[idx].available = 0;

    save_books(books, count);
    printf("Book borrowed successfully!\n");
}

void return_book(Book* books, size_t count) {
    int id;
    printf("Enter book ID to return: ");
    scanf_s("%d", &id);
    while (getchar() != '\n');

    int idx = find_index_by_id(books, count, id);
    if (idx == -1) {
        printf("Book not found.\n");
        return;
    }

    if (books[idx].available) {
        printf("Book is already marked as available.\n");
        return;
    }

    books[idx].available = 1;

    free(books[idx].borrower);
    free(books[idx].return_date);

    books[idx].borrower = strdup_safe("");
    books[idx].return_date = strdup_safe("");

    save_books(books, count);
    printf("Book returned successfully!\n");
}

void delete_book(Book** books_ptr, size_t* count_ptr) {
    Book* books = *books_ptr;
    size_t count = *count_ptr;

    if (count == 0) {
        printf("No books to delete.\n");
        return;
    }

    int id;
    printf("Enter book ID to delete: ");
    scanf_s("%d", &id);
    while (getchar() != '\n');

    int idx = find_index_by_id(books, count, id);
    if (idx == -1) {
        printf("Book not found.\n");
        return;
    }

    free(books[idx].title);
    free(books[idx].author);
    free(books[idx].borrower);
    free(books[idx].return_date);

    for (size_t i = idx; i < count - 1; i++) {
        books[i] = books[i + 1];
    }

    Book* newArr = realloc(books, (count - 1) * sizeof(Book));
    if (newArr || count - 1 == 0) {
        books = newArr;
    }

    *books_ptr = books;
    *count_ptr = count - 1;

    save_books(books, *count_ptr);
    printf("Book deleted successfully!\n");
}

void print_menu() {
    printf("\n=== Library Menu ===\n");
    printf("1. Add book\n");
    printf("2. Display all books\n");
    printf("3. Borrow book\n");
    printf("4. Return book\n");
    printf("5. Delete book\n");
    printf("6. Exit\n");
    printf("Choice: ");
}

int main() {
    Book* books = NULL;
    size_t count = 0;

    load_books(&books, &count);

    int choice;
    while (1) {
        print_menu();
        scanf_s("%d", &choice);
        while (getchar() != '\n');

        switch (choice) {
        case 1: add_book(&books, &count); break;
        case 2: display_all(books, count); break;
        case 3: borrow_book(books, count); break;
        case 4: return_book(books, count); break;
        case 5: delete_book(&books, &count); break;
        case 6:
            save_books(books, count);
            printf("Goodbye!\n");
            return 0;
        default:
            printf("Invalid choice.\n");
        }
    }
}

