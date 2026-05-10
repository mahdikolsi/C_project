#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>

/* --- UTILS --- */
typedef struct cell { char* data; struct cell* next; } Cell;
typedef Cell* List;
List* initList() { List* L = malloc(sizeof(List)); *L = NULL; return L; }
Cell* buildCell(char* ch) { Cell* c = malloc(sizeof(Cell)); c->data = strdup(ch); c->next = NULL; return c; }
void insertFirst(List *L, Cell* C) { C->next = *L; *L = C; }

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
    fscanf(f, "%64s", hash_string);
    fclose(f); remove(temp_filename);
    return hash_string;
}

void cp(char *to, char *from) {
    FILE *f1 = fopen(from, "r"), *f2 = fopen(to, "w");
    if (!f1 || !f2) return;
    char line[1024];
    while (fgets(line, sizeof(line), f1)) fputs(line, f2);
    fclose(f1); fclose(f2);
}

char* hashToPath(char* hash) {
    char* res = malloc(strlen(hash) + 2);
    res[0] = hash[0]; res[1] = hash[1]; res[2] = '/';
    strcpy(res + 3, hash + 2);
    return res;
}

void blobFile(char* file) {
    char* hash = sha256file(file);
    char* path = hashToPath(hash);
    char folder[3]; folder[0] = hash[0]; folder[1] = hash[1]; folder[2] = '\0';
    char cmd[20]; sprintf(cmd, "mkdir %s 2>nul", folder); system(cmd);
    cp(path, file);
    free(hash); free(path);
}

typedef struct { char* name; char* hash; int mode; } WorkFile;
typedef struct { WorkFile* tab; int size; int max_size; } WorkTree;
#define MAX_FILES 100

WorkTree* initWorkTree() {
    WorkTree* wt = (WorkTree*)malloc(sizeof(WorkTree));
    wt->tab = (WorkFile*)malloc(sizeof(WorkFile) * MAX_FILES);
    wt->size = 0; wt->max_size = MAX_FILES;
    return wt;
}

int appendWorkTree(WorkTree* wt, char* name, char* hash, int mode) {
    wt->tab[wt->size].name = strdup(name);
    wt->tab[wt->size].hash = hash ? strdup(hash) : NULL;
    wt->tab[wt->size].mode = mode;
    wt->size++;
    return 0;
}

int wttf(WorkTree* wt, char* file) {
    FILE* f = fopen(file, "w");
    for (int i = 0; i < wt->size; i++) {
        fprintf(f, "%s\t%s\t%d\n", wt->tab[i].name, wt->tab[i].hash ? wt->tab[i].hash : "no_hash", wt->tab[i].mode);
    }
    fclose(f); return 0;
}

char* blobWorkTree(WorkTree* wt) {
    char* fname = "temp_tree.t";
    wttf(wt, fname);
    char* hash = sha256file(fname);
    char* path = hashToPath(hash);
    char full_path[100]; sprintf(full_path, "%s.t", path);
    char folder[3]; folder[0] = hash[0]; folder[1] = hash[1]; folder[2] = '\0';
    char cmd[20]; sprintf(cmd, "mkdir %s 2>nul", folder); system(cmd);
    cp(full_path, fname);
    remove(fname); free(path);
    return hash;
}

List* listdir(char* root_dir) {
    DIR* dp = opendir(root_dir);
    if (dp == NULL) return NULL;
    List* L = initList();
    struct dirent* ep;
    while ((ep = readdir(dp)) != NULL) {
        if (strcmp(ep->d_name, ".") != 0 && strcmp(ep->d_name, "..") != 0) {
            insertFirst(L, buildCell(ep->d_name));
        }
    }
    closedir(dp);
    return L;
}

/*
 * QUESTION 5.2: Recursive Save
 */
char* saveWorkTree(WorkTree* wt, char* path) {
    for (int i = 0; i < wt->size; i++) {
        char full_path[1024];
        sprintf(full_path, "%s/%s", path, wt->tab[i].name);

        struct stat st;
        if (stat(full_path, &st) == -1) continue;

        if (S_ISREG(st.st_mode)) {
            blobFile(full_path);
            wt->tab[i].hash = sha256file(full_path);
            wt->tab[i].mode = st.st_mode;
        } 
        else if (S_ISDIR(st.st_mode)) {
            List* L = listdir(full_path);
            WorkTree* newWT = initWorkTree();
            Cell* curr = *L;
            while (curr != NULL) {
                appendWorkTree(newWT, curr->data, NULL, 0);
                curr = curr->next;
            }
            wt->tab[i].hash = saveWorkTree(newWT, full_path); // Recursion
            wt->tab[i].mode = st.st_mode;
        }
    }
    return blobWorkTree(wt);
}

int main() {
    printf("--- Final Test: saveWorkTree (Recursive Snapshot) ---\n");
    
    // We create a WorkTree for the CURRENT directory "."
    List* L = listdir(".");
    WorkTree* wt = initWorkTree();
    Cell* curr = *L;
    while (curr != NULL) {
        // We only add a few files for the test to be fast
        if (strstr(curr->data, ".c") || strstr(curr->data, ".txt")) {
            appendWorkTree(wt, curr->data, NULL, 0);
        }
        curr = curr->next;
    }

    printf("Starting recursive save...\n");
    char* root_hash = saveWorkTree(wt, ".");
    printf("\nSUCCESS! Your project's Master ID is: %s\n", root_hash);
    
    free(root_hash);
    return 0;
}
