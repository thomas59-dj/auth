#ifndef CRYPTO_H
#define CRYPTO_H

#include <sodium.h>

// Taille du hash Argon2id encodé par libsodium
#define HASH_STR_LEN crypto_pwhash_STRBYTES

int  crypto_init(void);
int  crypto_hash_password(const char *password, char hash_out[HASH_STR_LEN]);
int  crypto_verify_password(const char *password, const char *hash);
void crypto_secure_zero(void *ptr, size_t len);

#endif
