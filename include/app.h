#ifndef APP_H
#define APP_H

#include <stddef.h>
#include "app_types.h"
#include "validation.h"
#include "security.h"
#include "storage.h"

/* Shared terminal interface and input helpers. */
void ui_success(const char *message);
void ui_error(const char *message);
void ui_warning(const char *message);
void ui_info(const char *message);
const char *role_color(const char *role);
void section_color(const char *heading, const char *color);
void section(const char *heading);
void print_centered(const char *text);

int read_line_back(const char *prompt, char *buffer, size_t size);
int read_secret_back(const char *prompt, char *buffer, size_t size);
int confirm_action(const char *title, const char *detail, const char *question);
void ui_welcome(const char *role, const char *name);
void trim_lower(char *text);
int safe(const char *text);
int get_password(char *password, size_t size);
int confirm_password(const char *password);

extern int back_to_main_menu;

/* Shared exam metadata, question, and attempt operations. */
int next_id(const char *path);
int load_exams(Exam *exams);
int load_questions(Question *questions);
int save_exam(const Exam *exam);
int save_question(const Question *question);
int save_all_exams(const Exam *exams, int count);
int count_exam_questions(int exam_id);
void list_exams(int published_only);
void take_exam(const User *student, int practice_mode);

/* Authentication and role-specific application entry points. */
int admin_exists(void);
void setup_admin(void);
int authenticate(const char *required_role, User *logged_in);
void register_student(void);
void forgot_student_password(void);

void student_dashboard(const User *student);
void teacher_create_exam(const User *teacher);
void teacher_add_question(const User *teacher);
void teacher_publish(const User *teacher);
void teacher_dashboard(const User *teacher);
void admin_dashboard(void);
void coordinator_dashboard(void);

#endif
