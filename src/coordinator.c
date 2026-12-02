#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "app.h"

/* Department Coordinator module: reviews submitted exams and approves publication. */

/* Displays pending exams and approves eligible exams for publication. */
void coordinator_dashboard(void) {
    char choice[16];
    for (;;) {
        section_color("DEPARTMENT COORDINATOR DASHBOARD", role_color("DEPT_COORDINATOR"));
        print_centered("1. View All Exams");
        print_centered("2. Review Pending Exams");
        print_centered("3. Approve Exam for Publication");
        print_centered("0. Logout");
        read_line("Choice: ", choice, sizeof choice);
        if (strcmp(choice, "1") == 0) list_exams(0);
        else if (strcmp(choice, "2") == 0) {
            Exam exams[MAX_EXAMS]; int count = load_exams(exams), found = 0;
            puts("\nEXAMS WAITING FOR APPROVAL");
            for (int i = 0; i < count; i++) if (exams[i].active == EXAM_STATUS_PENDING) {
                printf("ID: %d | %s | %s | Teacher: %s\n", exams[i].id, exams[i].course, exams[i].title, exams[i].teacher);
                found = 1;
            }
            if (!found) puts("No exams are waiting for approval.");
        } else if (strcmp(choice, "3") == 0) {
            Exam exams[MAX_EXAMS]; int count = load_exams(exams), id, found = 0; char input[24];
            puts("Only exams containing at least one question can be approved.");
            read_line("Exam ID to approve (0 = cancel): ", input, sizeof input);
            id = atoi(input); if (id == 0) continue;
            for (int i = 0; i < count; i++) if (exams[i].id == id) {
                found = 1;
                if (exams[i].active == EXAM_STATUS_PUBLISHED) ui_warning("This exam is already published.");
                else if (exams[i].active != EXAM_STATUS_PENDING) ui_warning("Teacher must submit this draft for approval first.");
                else if (count_exam_questions(id) == 0) ui_error("The exam has no questions. Ask the Teacher to add questions first.");
                else {
                    exams[i].active = EXAM_STATUS_PUBLISHED;
                    if (save_all_exams(exams, count))
                        ui_success("Exam approved and published. Students can now access it.");
                    else
                        ui_error("The exam could not be published. The existing exam file was preserved.");
                }
                break;
            }
            if (!found) ui_error("Exam ID was not found.");
        } else if (strcmp(choice, "0") == 0) return;
        else ui_warning("Please choose a valid option.");
    }
}
