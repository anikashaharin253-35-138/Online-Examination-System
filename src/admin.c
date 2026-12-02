#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "app.h"

/* Admin module: creates staff accounts and manages system-level account status. */

/* Creates a Teacher account and stores only the derived password hash. */
void admin_create_teacher(void) {
    User u={0};
    char pw[128];
    section("CREATE TEACHER ACCOUNT");
    for(;;) {
        if(!read_line_back("Teacher name (0 = Main Menu): ", u.name, sizeof u.name))return;
        if(safe(u.name))break;
        puts("Name required.");
    }
    for(;;) {
        if(!read_line_back("Teacher DIU email (0 = Main Menu): ", u.email, sizeof u.email))return;
        trim_lower(u.email);
        if(is_valid_diu_email(u.email)&&!find_user_by_email(u.email, NULL))break;
        puts("Enter a unique @diu.edu.bd email.");
    }
    if(!get_password(pw, sizeof pw) || !confirm_password(pw))return;
    {
        char summary[220];
        snprintf(summary, sizeof summary, "Teacher: %s | Email: %s", u.name, u.email);
        if(!confirm_action("REVIEW TEACHER ACCOUNT", summary,
                           "Please verify the teacher details before saving this account.")) return;
    }
    if(!make_password_hash(pw, u.password_salt, sizeof u.password_salt, u.password_hash, sizeof u.password_hash)) {
        ui_error("Password protection setup failed. The account was not created.");
        return;
    }
    strcpy(u.role, "TEACHER");
    u.active=1;
    if(append_user(&u)) {
        ui_success("Teacher account created successfully.");
        ui_info("Please share the temporary login details through a secure channel.");
    } else ui_error("Teacher account could not be saved.");
}

/* Creates an authorized Department Coordinator account. */
void admin_create_coordinator(void) {
    User u = {0}; char password[128];
    section("CREATE DEPARTMENT COORDINATOR ACCOUNT");
    for (;;) {
        if (!read_line_back("Coordinator name (0 = Main Menu): ", u.name, sizeof u.name)) return;
        if (safe(u.name)) break;
        ui_warning("Please enter a valid name.");
    }
    for (;;) {
        if (!read_line_back("Coordinator DIU email (0 = Main Menu): ", u.email, sizeof u.email)) return;
        trim_lower(u.email);
        if (is_valid_diu_email(u.email) && !find_user_by_email(u.email, NULL)) break;
        ui_warning("Enter a unique valid @diu.edu.bd email.");
    }
    if (!get_password(password, sizeof password) || !confirm_password(password)) return;
    if (!make_password_hash(password, u.password_salt, sizeof u.password_salt, u.password_hash, sizeof u.password_hash)) {
        ui_error("Password hashing failed. Account was not created."); return;
    }
    strcpy(u.role, "DEPT_COORDINATOR"); u.active = 1;
    if (append_user(&u)) ui_success("Department Coordinator account created successfully.");
    else ui_error("Could not save the Coordinator account.");
}

/* Displays registered account names, roles, and activation status. */
void admin_users(void) {
    FILE *f=fopen("data/users.csv", "r");
    char b[1024];
    if(!f) {
        puts("No users found.");
        return;
    }
    section("REGISTERED USERS");
    puts("NAME                           EMAIL                                    ROLE       STATUS");
    while(fgets(b, sizeof b, f)) {
        char *v[9], *p=b;
        int k=0;
        while(k<9) {
            v[k++]=p;
            p=strchr(p, ',');
            if(!p)break;
            *p++='\0';
        }
        if(k>=9)printf("%-30.30s %-40.40s %-10.10s %s\n", v[0], v[1], v[7], atoi(v[8])?"Active":"Suspended");
    }
    fclose(f);
}

/* Activates or suspends the account selected by the Admin. */
void admin_suspend(void) {
    char e[EMAIL_SIZE], b[16];
    User u;
    if(!read_line_back("Account DIU email (0 = Main Menu): ", e, sizeof e))return;
    trim_lower(e);
    if(!find_user_by_email(e, &u)) {
        puts("Account not found.");
        return;
    }
    if(!strcmp(u.role, "ADMIN")) {
        puts("Admin account cannot be suspended here.");
        return;
    }
    printf("1. Activate  2. Suspend (%s): ", u.active?"currently active":"currently suspended");
    if(!read_line_back("", b, sizeof b))return;
    if((!strcmp(b, "1")||!strcmp(b, "2"))&&update_user_status(e, !strcmp(b, "1")))puts("Account status updated.");
    else puts("No changes made.");
}

/* Provides the Admin dashboard and its account-management actions. */
void admin_dashboard(void) {
    char c[16];
    for(;;) {
        section_color("ADMIN DASHBOARD", role_color("ADMIN"));
        print_centered("1. Create Teacher Account");
        print_centered("2. Create Department Coordinator Account");
        print_centered("3. View Registered Users");
        print_centered("4. Activate/Suspend Account");
        print_centered("5. View All Exams");
        print_centered("0. Logout");
        read_line("Choice: ", c, sizeof c);
        if(!strcmp(c, "1"))admin_create_teacher();
        else if(!strcmp(c, "2"))admin_create_coordinator();
        else if(!strcmp(c, "3"))admin_users();
        else if(!strcmp(c, "4"))admin_suspend();
        else if(!strcmp(c, "5"))list_exams(0);
        else if(!strcmp(c, "0"))return;
        else ui_warning("That option is not available. Please choose 0-5.");
        if(back_to_main_menu) { back_to_main_menu=0; return; }
    }
}
