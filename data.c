#include "data.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

int data_exists(void) {
    FILE *f = fopen(AUTH_FILE, "r");
    if (f) { fclose(f); return 1; }
    return 0;
}

int data_load(AuthData *out) {
    FILE *f = fopen(AUTH_FILE, "rb");
    if (!f) return -1;
    size_t n = fread(out, sizeof(AuthData), 1, f);
    fclose(f);
    return (n == 1) ? 0 : -1;
}

int data_save(const AuthData *in) {
    // Crée le répertoire si nécessaire
    mkdir("/etc/my_locker", 0700);
    // Pour tests : mkdir("/tmp/my_locker", 0700);

    FILE *f = fopen(AUTH_FILE, "wb");
    if (!f) { perror("[DATA] fopen"); return -1; }
    size_t n = fwrite(in, sizeof(AuthData), 1, f);
    fclose(f);
    return (n == 1) ? 0 : -1;
}
