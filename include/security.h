#ifndef SECURITY_H
#define SECURITY_H
#include <stddef.h>
#define SALT_HEX_LENGTH 33
#define HASH_HEX_LENGTH 65
int make_password_hash(const char *password, char *salt_hex, size_t salt_size, char *hash_hex, size_t hash_size);
int verify_password_hash(const char *password, const char *salt_hex, const char *expected_hash);
#endif
