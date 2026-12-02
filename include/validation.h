#ifndef VALIDATION_H
#define VALIDATION_H
#include <stdbool.h>
#include <stddef.h>
bool is_valid_diu_email(const char *email);
int password_strength_errors(const char *password, char *message, size_t message_size);
void read_line(const char *prompt, char *buffer, size_t size);
void read_secret(const char *prompt, char *buffer, size_t size);
#endif
