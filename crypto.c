#include "crypto.h"
#include <stdio.h>
#include <string.h>

int crypto_init(void) {
    if (sodium_init() < 0) {
        fprintf(stderr, "[CRYPTO] Impossible d'initialiser libsodium\n");
        return -1;
    }
    return 0;
}

int crypto_hash_password(const char *password, char hash_out[HASH_STR_LEN]) {
    if (crypto_pwhash_str(
            hash_out,
            password, strlen(password),
            crypto_pwhash_OPSLIMIT_INTERACTIVE,
            crypto_pwhash_MEMLIMIT_INTERACTIVE) != 0) {
        fprintf(stderr, "[CRYPTO] Mémoire insuffisante pour le hashage\n");
        return -1;
    }
    return 0;
}

int crypto_verify_password(const char *password, const char *hash) {
    return crypto_pwhash_str_verify(hash, password, strlen(password));
    // retourne 0 si correct, -1 sinon
}

void crypto_secure_zero(void *ptr, size_t len) {
    sodium_memzero(ptr, len);
}
