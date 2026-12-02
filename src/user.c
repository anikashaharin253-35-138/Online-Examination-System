#define UI_RESET "\033[0m"
#define UI_YELLOW "\033[33m"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "app.h"

/* User module: shared authentication, initial Admin setup, registration, and recovery. */

/* Checks whether users.csv already contains an Admin account. */
int admin_exists(void)
{
    FILE *file = fopen("data/users.csv", "r");
    char line[1024];

    if (file == NULL)
    {
        return 0;
    }

    while (fgets(line, sizeof(line), file) != NULL)
    {
        char *field = line;
        int column;

        /* Role is the 8th CSV column (column number 7). */
        for (column = 0; column < 7; column++)
        {
            field = strchr(field, ',');
            if (field == NULL)
            {
                break;
            }
            field++;
        }

        if (field != NULL && strncmp(field, "ADMIN,", 6) == 0)
        {
            fclose(file);
            return 1;
        }
    }

    fclose(file);
    return 0;
}

/* Creates the initial Admin account when no Admin record exists. */
void setup_admin(void)
{
    User user = {0};
    char password[128];

    section("FIRST-TIME ADMIN SETUP");
    puts("Create the primary administrator account.");

    while (1)
    {
        read_line("Admin full name: ", user.name, sizeof(user.name));

        if (safe(user.name))
        {
            break;
        }

        puts("Name is required. Commas are not allowed.");
    }

    while (1)
    {
        read_line("Admin DIU email: ", user.email, sizeof(user.email));
        trim_lower(user.email);

        if (is_valid_diu_email(user.email) &&
            !find_user_by_email(user.email, NULL))
        {
            break;
        }

        puts("Enter a unique valid @diu.edu.bd email.");
    }

    {
        char message[256], confirm[128];
        while (1) {
            read_secret("Password: ", password, sizeof(password));
            if (!password_strength_errors(password, message, sizeof(message))) break;
            printf("Password must contain: %s\n", message);
        }
        while (1) {
            read_secret("Confirm password: ", confirm, sizeof(confirm));
            if (strcmp(password, confirm) == 0) break;
            ui_warning("Those passwords do not match. Please enter them again.");
        }
    }

    if (!make_password_hash(password,
                            user.password_salt,
                            sizeof(user.password_salt),
                            user.password_hash,
                            sizeof(user.password_hash)))
    {
        puts("Secure password setup failed.");
        return;
    }

    strcpy(user.role, "ADMIN");
    user.active = 1;

    if (append_user(&user))
    {
        ui_success("Admin account created successfully. You can now manage the system.");
    }
    else
    {
        ui_error("Could not save the Admin account. Please check data-folder permissions.");
    }
}

/* Verifies email, role, account status, and password hash during login. */
int authenticate(const char *role, User *logged)
{
    char email[EMAIL_SIZE];
    char password[128];
    User user;
    int attempt;

    section("ACCOUNT LOGIN");

    if (!read_line_back("DIU email (0 = Main Menu): ", email, sizeof(email))) return 0;
    trim_lower(email);

    if (!is_valid_diu_email(email))
    {
        ui_error("That email format is not valid. Please use your @diu.edu.bd address.");
        return 0;
    }

    if (!find_user_by_email(email, &user) ||
        strcmp(user.role, role) != 0)
    {
        ui_error("We could not find an account for this role and email. Please check both and try again.");
        return 0;
    }

    if (user.active == 0)
    {
        ui_warning("This account is currently inactive. Please contact the Admin for assistance.");
        return 0;
    }

    for (attempt = 1; attempt <= MAX_LOGIN_ATTEMPTS; attempt++)
    {
        if (!read_secret_back("Password (0 = Main Menu): ", password, sizeof(password))) return 0;

        if (verify_password_hash(password,
                                 user.password_salt,
                                 user.password_hash))
        {
            *logged = user;
            ui_welcome(role, user.name);
            return 1;
        }

        printf("%s[ SECURITY ]%s Password did not match. %d attempt(s) remaining.\n",
               UI_YELLOW, UI_RESET, MAX_LOGIN_ATTEMPTS - attempt);
    }

    ui_error("Login paused after three incorrect attempts. Please return to the menu and try again carefully.");
    return 0;
}

/* Validates a DIU email and securely creates a Student account. */
void register_student(void) {
    User u={0};
    char pw[128], ans[160], c[16];
    section("STUDENT REGISTRATION");
    for(;;) {
        if(!read_line_back("Full name (0 = Main Menu): ", u.name, sizeof u.name))return;
        if(safe(u.name))break;
        ui_warning("Please enter a name without commas or the | character.");
    }
    for(;;) {
        if(!read_line_back("DIU email (0 = Main Menu): ", u.email, sizeof u.email))return;
        trim_lower(u.email);
        if(!is_valid_diu_email(u.email)) {
            ui_warning("Please enter a valid DIU email ending with @diu.edu.bd.");
            continue;
        }
        if(find_user_by_email(u.email, NULL)) {
            ui_warning("This email already has an account. Try signing in instead.");
            continue;
        }
        break;
    }
    if(!get_password(pw, sizeof pw) || !confirm_password(pw))return;
    ui_info("Choose a security question. You will need its answer if you reset your password.");
    puts("1) First school  2) First teacher  3) Favourite colour");
    puts("Enter 0 at any prompt to return to Main Menu.");
    for(;;) {
        if(!read_line_back("Choose 1-3: ", c, sizeof c))return;
        if(!strcmp(c, "1")) {
            strcpy(u.security_question, "Name of your first school?");
            break;
        }
        if(!strcmp(c, "2")) {
            strcpy(u.security_question, "Name of your first teacher?");
            break;
        }
        if(!strcmp(c, "3")) {
            strcpy(u.security_question, "Favourite colour?");
            break;
        }
        ui_warning("Please choose 1, 2 or 3.");
    }
    for(;;) {
        if(!read_secret_back("Security answer (0 = Main Menu): ", ans, sizeof ans))return;
        trim_lower(ans);
        if(safe(ans))break;
        ui_warning("Please provide an answer to continue.");
    }
    {
        char summary[220];
        snprintf(summary, sizeof summary, "Student: %s | Email: %s", u.name, u.email);
        if(!confirm_action("REVIEW REGISTRATION", summary,
                           "Please review these details before creating the account.")) return;
    }
    if(!make_password_hash(pw, u.password_salt, sizeof u.password_salt, u.password_hash, sizeof u.password_hash)||!make_password_hash(ans, u.answer_salt, sizeof u.answer_salt, u.answer_hash, sizeof u.answer_hash)) {
        ui_error("Secure account setup could not be completed. No account was created.");
        return;
    }
    strcpy(u.role, "STUDENT");
    u.active=1;
    if(append_user(&u)) {
        ui_success("Your student account has been created. You can now sign in.");
        ui_info("Welcome aboard! Keep your password private.");
    } else ui_error("Registration could not be saved. Please try again or contact support.");
}

/* Resets a Student password after verifying the recovery answer. */
void forgot_student_password(void) {
    char e[EMAIL_SIZE], ans[160], pw[128], salt[SALT_SIZE], hash[HASH_SIZE];
    User u;
    int i;
    if(!read_line_back("Registered DIU email (0 = Main Menu): ", e, sizeof e))return;
    trim_lower(e);
    if(!find_user_by_email(e, &u)||strcmp(u.role, "STUDENT")) {
        puts("Student account not found.");
        return;
    }
    printf("Security question: %s\n", u.security_question);
    for(i=0;i<MAX_LOGIN_ATTEMPTS;i++) {
        if(!read_secret_back("Answer (0 = Main Menu): ", ans, sizeof ans))return;
        trim_lower(ans);
        if(verify_password_hash(ans, u.answer_salt, u.answer_hash))break;
        puts("Incorrect answer.");
    }
    if(i==MAX_LOGIN_ATTEMPTS) {
        puts("Recovery verification failed.");
        return;
    }
    if(!get_password(pw, sizeof pw) || !confirm_password(pw))return;
    if(!confirm_action("CONFIRM PASSWORD CHANGE", e,
                       "The existing password will be replaced. Continue only if this is your account.")) return;
    if(make_password_hash(pw, salt, sizeof salt, hash, sizeof hash)&&update_user_password(e, salt, hash))
        ui_success("Your password has been updated. You can now sign in with the new password.");
    else ui_error("Password update failed. Your previous password remains unchanged.");
}
