#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>
#include "validation.h"
#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif
/* Read one complete line and remove its newline character. */
void read_line(const char *prompt, char *buffer, size_t size)
{
    int ch;
    size_t length;
    if (size == 0) return;
    if (prompt != NULL) printf("%s", prompt);
    fflush(stdout);
    if (fgets(buffer, (int)size, stdin) == NULL)
    {
        buffer[0] = '\0';
        puts("\nInput closed. Exiting safely.");
        exit(0);
    }
    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n')
    buffer[length - 1] = '\0';
    else
    while ((ch = getchar()) != '\n' && ch != EOF)  {
    }
}
/* Read a password without displaying the typed characters. */
void read_secret(const char *prompt, char *buffer, size_t size)
{
    if (size == 0) return;
    #ifdef _WIN32
    size_t length = 0;
    int ch;
    #endif
    if (prompt != NULL) printf("%s", prompt);
    fflush(stdout);
    #ifdef _WIN32
    while ((ch = _getch()) != '\r' && ch != '\n')
    {
        if (ch == 8) /* Backspace */
        {
        if (length > 0) length--;
        }
        else if (ch == 3) /* Ctrl+C */
        {
        buffer[0] = '\0';
        putchar('\n');
        return;
        }
        else if (ch >= 32 && ch <= 126 && length < size - 1)
        buffer[length++] = (char)ch;
    }
    buffer[length] = '\0';
    putchar('\n');
    #else
    {
        struct termios old_settings, new_settings;
        bool echo_disabled = false;
        if (tcgetattr(STDIN_FILENO, &old_settings) == 0)
        {
            new_settings = old_settings;
            new_settings.c_lflag &= (tcflag_t)~ECHO;
            if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &new_settings) == 0)
            echo_disabled = true;
        }
        read_line(NULL, buffer, size);
        if (echo_disabled)
        {
            (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, &old_settings);
            putchar('\n');
        }
    }
    #endif
}
bool is_valid_diu_email(const char *email)
{
    const char *at = strchr(email, '@');
    const char *p;
    if (at == NULL || at == email || strchr(at + 1, '@') != NULL) return false;
    if (strcmp(at, "@diu.edu.bd") != 0) return false;
    for (p = email; p < at; p++)
    if (!(isalnum((unsigned char)*p) || *p == '.' || *p == '_' ||
    *p == '-' || *p == '+')) return false;
    return true;
}
/* Return 1 when the password is weak, otherwise return 0. */
int password_strength_errors(const char *password, char *message, size_t size)
{
    bool upper = false, lower = false, digit = false, special = false;
    size_t length = strlen(password);
    for (const unsigned char *p = (const unsigned char *)password; *p; p++)
    {
        if (isupper(*p)) upper = true;
        else if (islower(*p)) lower = true;
        else if (isdigit(*p)) digit = true;
        else special = true;
    }
    if (size == 0) return 1;
    message[0] = '\0';
    if (length < 8) strncat(message, "8+ characters, ", size - strlen(message) - 1);
    if (!upper) strncat(message, "uppercase letter, ", size - strlen(message) - 1);
    if (!lower) strncat(message, "lowercase letter, ", size - strlen(message) - 1);
    if (!digit) strncat(message, "number, ", size - strlen(message) - 1);
    if (!special) strncat(message, "special character, ", size - strlen(message) - 1);
    return message[0] != '\0';
}
