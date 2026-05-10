#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * hashFile: Calculates the SHA256 hash of 'source' 
 * and saves it into 'dest'.
 */
int hashFile(char* source, char* dest) {
    char command[1024];
    // We use findstr /v ":" because extra lines have colons, but the hash itself doesn't.
    // This works in both English and French Windows!
    sprintf(command, "certutil -hashfile \"%s\" SHA256 | findstr /v \":\" > \"%s\"", source, dest);
    return system(command);
}

/*
 * sha256file: Returns a string containing the SHA256 hash.
 * This is Question 1.4.
 */
char* sha256file(char* file) {
    char* temp_filename = "temp_hash.txt";

    // 1. Create the temp file with the hash
    if (hashFile(file, temp_filename) != 0) {
        return NULL;
    }

    // 2. Open and read the temp file
    FILE* f = fopen(temp_filename, "r");
    if (f == NULL) return NULL;

    // 3. Allocate 65 bytes (64 for hash + 1 for \0)
    char* hash_string = malloc(65 * sizeof(char));
    if (hash_string == NULL) {
        fclose(f);
        return NULL;
    }

    // 4. Read the 64 characters
    if (fscanf(f, "%64s", hash_string) != 1) {
        free(hash_string);
        fclose(f);
        return NULL;
    }

    fclose(f);
    
    // 5. Clean up the temp file
    remove(temp_filename);

    return hash_string;
}

int main() {
    printf("--- Testing Question 1.4: sha256file ---\n");
    
    char* res = sha256file("main.c");
    
    if (res != NULL) {
        printf("The result string is: %s\n", res);
        free(res); // Important! Give the memory back.
    } else {
        printf("Failed to get hash string.\n");
    }

    return 0;
}
