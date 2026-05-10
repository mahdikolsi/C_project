#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --- STRUCTURES --- */
typedef struct cell {
    char* data;
    struct cell* next;
} Cell;

typedef Cell* List;

/* --- Q2.1 --- */
List* initList() {
    List* L = (List*)malloc(sizeof(List));
    if (L != NULL) *L = NULL;
    return L;
}

/* --- Q2.2 --- */
Cell* buildCell(char* ch) {
    Cell* new_cell = (Cell*)malloc(sizeof(Cell));
    if (new_cell != NULL) {
        new_cell->data = strdup(ch);
        new_cell->next = NULL;
    }
    return new_cell;
}

/* --- Q2.3 --- */
void insertFirst(List *L, Cell* C) {
    if (L != NULL && C != NULL) {
        C->next = *L;
        *L = C;
    }
}

/* --- Q2.4 --- */
char* ltos(List* L) {
    if (L == NULL || *L == NULL) return strdup("");
    int size = 0;
    Cell* curr = *L;
    while (curr != NULL) {
        size += strlen(curr->data) + 1;
        curr = curr->next;
    }
    char* res = (char*)malloc(sizeof(char) * size);
    if (res == NULL) return NULL;
    res[0] = '\0';
    curr = *L;
    while (curr != NULL) {
        strcat(res, curr->data);
        if (curr->next != NULL) strcat(res, "|");
        curr = curr->next;
    }
    return res;
}

/* --- Q2.7 --- */
List* stol(char* s) {
    List* L = initList();
    if (s == NULL || strlen(s) == 0) return L;
    char* tmp = strdup(s);
    char* token = strtok(tmp, "|");
    while (token != NULL) {
        insertFirst(L, buildCell(token));
        token = strtok(NULL, "|");
    }
    free(tmp);
    return L;
}

/* --- QUESTION 2.8: Save list to file --- */
void ltof(List* L, char* path) {
    char* s = ltos(L);
    if (s == NULL) return;
    FILE* f = fopen(path, "w");
    if (f != NULL) {
        fprintf(f, "%s", s);
        fclose(f);
    }
    free(s);
}

/* --- QUESTION 2.8: Load list from file --- */
List* ftol(char* path) {
    FILE* f = fopen(path, "r");
    if (f == NULL) return initList();
    char buffer[2048];
    if (fgets(buffer, sizeof(buffer), f) == NULL) {
        fclose(f);
        return initList();
    }
    fclose(f);
    return stol(buffer);
}

/* --- MAIN TEST --- */
int main() {
    printf("--- Final Test for Section 1.2: File I/O ---\n");

    // 1. Create a list
    List* my_list = initList();
    insertFirst(my_list, buildCell("fileC.txt"));
    insertFirst(my_list, buildCell("fileB.txt"));
    insertFirst(my_list, buildCell("fileA.txt"));
    
    // 2. Save it
    printf("Saving to list_storage.txt...\n");
    ltof(my_list, "list_storage.txt");

    // 3. Load it into a new list
    printf("Loading back from list_storage.txt...\n");
    List* loaded = ftol("list_storage.txt");

    // 4. Check if it matches
    char* result = ltos(loaded);
    printf("Reconstructed List: %s\n", result);
    
    free(result);
    return 0;
}
