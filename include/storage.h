#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>

#define EMAIL_SIZE 120
#define NAME_SIZE 80
#define QUESTION_SIZE 160
#define SALT_SIZE 33
#define HASH_SIZE 65
#define ROLE_SIZE 24

/* Shared account record used by authentication and role modules. */
typedef struct {
    char name[NAME_SIZE];
    char email[EMAIL_SIZE];
    char password_salt[SALT_SIZE];
    char password_hash[HASH_SIZE];
    char security_question[QUESTION_SIZE];
    char answer_salt[SALT_SIZE];
    char answer_hash[HASH_SIZE];
    char role[ROLE_SIZE];
    int active;
} User;

/* User CSV operations. */
bool find_user_by_email(const char *email, User *out);
bool append_user(const User *user);
bool update_user_password(const char *email, const char *salt, const char *hash);
bool update_user_status(const char *email, int active);

#endif
