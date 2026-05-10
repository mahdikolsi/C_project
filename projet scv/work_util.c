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

int inWorkTree(WorkTree* wt, char* name) {
    for (int i = 0; i < wt->size; i++) {
        if (strcmp(wt->tab[i].name, name) == 0) return i;
    }
    return -1;
}

int appendWorkTree(WorkTree* wt, char* name, char* hash, int mode) {
    if (inWorkTree(wt, name) != -1) return -1;
    wt->tab[wt->size].name = strdup(name);
    wt->tab[wt->size].hash = hash ? strdup(hash) : NULL;
    wt->tab[wt->size].mode = mode;
    wt->size++;
    return 0;
}

char* wfts(WorkFile* wf) {
    char* str = (char*)malloc(sizeof(char) * 512);
    sprintf(str, "%s\t%s\t%d", wf->name, wf->hash ? wf->hash : "no_hash", wf->mode);
    return str;
}

WorkFile* stwf(char* ch) {
    char name[256], hash[256];
    int mode;
    sscanf(ch, "%s\t%s\t%d", name, hash, &mode);
    WorkFile* wf = (WorkFile*)malloc(sizeof(WorkFile));
    wf->name = strdup(name);
    wf->hash = strcmp(hash, "no_hash") == 0 ? NULL : strdup(hash);
    wf->mode = mode;
    return wf;
}

char* wtts(WorkTree* wt) {
    char* res = (char*)malloc(sizeof(char) * wt->size * 512);
    res[0] = '\0';
    for (int i = 0; i < wt->size; i++) {
        char* s = wfts(&(wt->tab[i]));
        strcat(res, s); strcat(res, "\n");
        free(s);
    }
    return res;
}

int wttf(WorkTree* wt, char* file) {
    char* s = wtts(wt);
    FILE* f = fopen(file, "w");
    if (f) { fprintf(f, "%s", s); fclose(f); free(s); return 0; }
    free(s); return -1;
}

WorkTree* stwt(char* s) {
    WorkTree* wt = initWorkTree();
    char* tmp = strdup(s);
    char* token = strtok(tmp, "\n");
    while (token != NULL) {
        WorkFile* wf = stwf(token);
        appendWorkTree(wt, wf->name, wf->hash, wf->mode);
        free(wf->name); free(wf->hash); free(wf);
        token = strtok(NULL, "\n");
    }
    free(tmp);
    return wt;
}

WorkTree* ftwt(char* file) {
    FILE* f = fopen(file, "r");
    if (f == NULL) return NULL;
    char buf[1024 * 10]; buf[0] = '\0';
    char line[512];
    while (fgets(line, sizeof(line), f)) strcat(buf, line);
    fclose(f);
    return stwt(buf);
}

char* blobWorkTree(WorkTree* wt) {
    char* fname = "temp_tree.t";
    wttf(wt, fname);
    char* hash = sha256file(fname);
    char* path = hashToPath(hash);
    char full_path[1024]; sprintf(full_path, "%s.t", path);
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
            wt->tab[i].hash = saveWorkTree(newWT, full_path);
            wt->tab[i].mode = st.st_mode;
        }
    }
    return blobWorkTree(wt);
}

void restoreWorkTree(WorkTree* wt, char* path) {
    for (int i = 0; i < wt->size; i++) {
        char target[1024]; sprintf(target, "%s/%s", path, wt->tab[i].name);
        char* h_path = hashToPath(wt->tab[i].hash);
        char blob[1024];
        if (S_ISREG(wt->tab[i].mode)) {
            sprintf(blob, "%s", h_path);
            cp(target, blob);
            chmod(target, wt->tab[i].mode);
        } else if (S_ISDIR(wt->tab[i].mode)) {
            char cmd[1100]; sprintf(cmd, "mkdir \"%s\" 2>nul", target); system(cmd);
            sprintf(blob, "%s.t", h_path);
            WorkTree* sub = ftwt(blob);
            if (sub) restoreWorkTree(sub, target);
        }
        free(h_path);
    }
}

int main() {
    printf("--- Final Section 5 Test: save and restore ---\n");
    List* L = listdir(".");
    WorkTree* wt = initWorkTree();
    for (Cell* curr = *L; curr; curr = curr->next) {
        if (strstr(curr->data, ".c")) appendWorkTree(wt, curr->data, NULL, 0);
    }
    char* master_hash = saveWorkTree(wt, ".");
    printf("Snapshot created! ID: %s\n", master_hash);

    printf("\nRestoring project into 'restored_files' folder...\n");
    system("mkdir restored_files 2>nul");
    restoreWorkTree(wt, "restored_files");
    printf("Check the 'restored_files' folder. Your code should be there!\n");

    free(master_hash);
    return 0;
}
