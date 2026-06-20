#ifndef DATA_H
#define DATA_H

#include "crypto.h"

#define AUTH_FILE "/etc/my_locker/auth.dat"
// Pour les tests sans root, décommente la ligne suivante :
// #define AUTH_FILE "/tmp/auth.dat"

typedef struct {
    char pass1[HASH_STR_LEN];    // Mot de passe actif (N)
    char pass2[HASH_STR_LEN];    // Génération N-1
    char pass3[HASH_STR_LEN];    // Génération N-2
    char urgence[HASH_STR_LEN];  // Mot de passe d'urgence
} AuthData;

int  data_exists(void);
int  data_load(AuthData *out);
int  data_save(const AuthData *in);

#endif
