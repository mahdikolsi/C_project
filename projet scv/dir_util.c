#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>

/* --- SECTION 1.1 REUSE --- */
int hashFile(char* source, char* dest) {
    char command[1024];
    sprintf(command, "certutil -hashfile \"%s\" SHA256 | findstr /v \":\" > \"%s\"", source, dest);
    return system(command);
}

char* sha256file(char* file) {
    char* temp_filename = "temp_hash.txt";
    if (hashFile(file, temp_filename) != 0) return NULL;
    FILE* f = fopen(temp_filename, "r");
    if (f == NULL) return NULL;
    char* hash_string = malloc(65 * sizeof(char));
    if (fscanf(f, "%64s", hash_string) != 1) {
        free(hash_string);
        fclose(f);
        return NULL;
    }
    fclose(f);
    remove(temp_filename);
    return hash_string;
}

/* --- SECTION 1.2 REUSE --- */
typedef struct cell {
    char* data;
    struct cell* next;
} Cell;
typedef Cell* List;
List* initList() { List* L = malloc(sizeof(List)); *L = NULL; return L; }
Cell* buildCell(char* ch) { Cell* c = malloc(sizeof(Cell)); c->data = strdup(ch); c->next = NULL; return c; }
void insertFirst(List *L, Cell* C) { C->next = *L; *L = C; }

/* --- SECTION 1.3 --- */

int file_exists(char *file) {
    FILE *f = fopen(file, "r");
    if (f) { fclose(f); return 1; }
    return 0;
}

void cp(char *to, char *from) {
    FILE *f_from = fopen(from, "r");
    if (f_from == NULL) return;
    FILE *f_to = fopen(to, "w");
    if (f_to == NULL) { fclose(f_from); return; }
    char line[1024];
    while (fgets(line, sizeof(line), f_from) != NULL) fputs(line, f_to);
    fclose(f_from);
    fclose(f_to);
}

char* hashToPath(char* hash) {
    if (hash == NULL) return NULL;
    char* res = malloc(strlen(hash) + 2);
    res[0] = hash[0]; res[1] = hash[1]; res[2] = '/';
    strcpy(res + 3, hash + 2);
    return res;
}

/*
 * QUESTION 3.5: Create a blob
 */
void blobFile(char* file) {
    char* hash = sha256file(file);
    if (hash == NULL) return;
    
    char* path = hashToPath(hash);
    
    // Create subfolder (Windows style)
    char folder[3];
    folder[0] = hash[0]; folder[1] = hash[1]; folder[2] = '\0';
    char cmd[20];
    sprintf(cmd, "mkdir %s 2>nul", folder);
    system(cmd);

    cp(path, file);
    
    printf("Stored '%s' as blob: %s\n", file, path);
    
    free(hash);
    free(path);
}

int main() {
    printf("--- Final Test for Section 1.3: blobFile ---\n");
    blobFile("main.c");
    return 0;
}
