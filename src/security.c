#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "security.h"
#define SALT_BYTES 16
#define HASH_BYTES 32
#define PBKDF2_ROUNDS 200000
#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#elif defined(__APPLE__)
#include <CommonCrypto/CommonKeyDerivation.h>
#include <CommonCrypto/CommonRandom.h>
#else
#include <openssl/evp.h>
#include <openssl/rand.h>
#endif
/* Convert binary bytes into a hexadecimal string for text-file storage. */
static void to_hex(const uint8_t *in, size_t n, char *out)
{
    static const char digits[] = "0123456789abcdef";
    for (size_t i = 0; i < n; i++)
    {
        out[2 * i] = digits[in[i] >> 4];
        out[2 * i + 1] = digits[in[i] & 15];
    }
    out[2 * n] = '\0';
}
/* Convert a saved hexadecimal string back into binary bytes. */
static int from_hex(const char *in, uint8_t *out, size_t n)
{
    if (strlen(in) != 2 * n) return 0;
    for (size_t i = 0; i < n; i++)
    {
        unsigned int value;
        if (sscanf(in + 2 * i, "%2x", &value) != 1) return 0;
        out[i] = (uint8_t)value;
    }
    return 1;
}
/* Generate a cryptographically secure random salt. */
static int generate_salt(uint8_t *salt, size_t size)
{
    #ifdef _WIN32
    return BCryptGenRandom(NULL, salt, (ULONG)size, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
    #elif defined(__APPLE__)
    return CCRandomGenerateBytes(salt, size) == kCCSuccess;
    #else
    return RAND_bytes(salt, (int)size) == 1;
    #endif
}
/* Derive a PBKDF2-HMAC-SHA256 hash using the platform's native crypto API. */
static int derive_hash(const char *password, const uint8_t *salt, uint8_t *hash)
{
    #ifdef _WIN32
    return BCryptDeriveKeyPBKDF2(
    BCRYPT_SHA256_ALGORITHM, (PUCHAR)password, (ULONG)strlen(password), (PUCHAR)salt, SALT_BYTES, PBKDF2_ROUNDS, hash, HASH_BYTES, 0) == 0;
    #elif defined(__APPLE__)
    return CCKeyDerivationPBKDF(
    kCCPBKDF2, password, strlen(password), salt, SALT_BYTES, kCCPRFHmacAlgSHA256, PBKDF2_ROUNDS, hash, HASH_BYTES) == kCCSuccess;
    #else
    return PKCS5_PBKDF2_HMAC(password, (int)strlen(password), salt, SALT_BYTES, PBKDF2_ROUNDS, EVP_sha256(), HASH_BYTES, hash) == 1;
    #endif
}
int make_password_hash(const char *password, char *salt_hex, size_t salt_size, char *hash_hex, size_t hash_size)
{
    uint8_t salt[SALT_BYTES], hash[HASH_BYTES];
    if (salt_size < SALT_HEX_LENGTH || hash_size < HASH_HEX_LENGTH) return 0;
    if (!generate_salt(salt, sizeof salt) || !derive_hash(password, salt, hash))
    return 0;
    to_hex(salt, sizeof salt, salt_hex);
    to_hex(hash, sizeof hash, hash_hex);
    return 1;
}
int verify_password_hash(const char *password, const char *salt_hex, const char *expected_hash)
{
    uint8_t salt[SALT_BYTES], actual[HASH_BYTES], expected[HASH_BYTES];
    if (!from_hex(salt_hex, salt, sizeof salt) ||
    !from_hex(expected_hash, expected, sizeof expected) ||
    !derive_hash(password, salt, actual))
    return 0;
    /* Compare all bytes so the check does not stop at the first mismatch. */
    uint8_t difference = 0;
    for (size_t i = 0; i < sizeof actual; i++)
    difference |= (uint8_t)(actual[i] ^ expected[i]);
    return difference == 0;
}
