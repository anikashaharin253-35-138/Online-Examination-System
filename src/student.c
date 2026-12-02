#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "app.h"

/* Student module: published exams, practice sessions, and result history. */

/* Displays the Student's submitted scores and submission dates. */
void student_results(const User *u) {
    FILE *f=fopen("data/results.csv", "r");
    char b[512];
    int found=0;
    if(!f) {
        puts("No results available yet.");
        return;
    }
    section("MY EXAM RESULTS");
    while(fgets(b, sizeof b, f)) {
        char email[EMAIL_SIZE];
        int id, score, total;
        long ts;
        if(sscanf(b, "%119[^,],%d,%d,%d,%ld", email, &id, &score, &total, &ts)==5&&!strcmp(email, u->email)) {
            printf("Exam ID: %d | Score: %d/%d | Date: %s", id, score, total, ctime(&ts));
            found=1;
        }
    }
    fclose(f);
    if(!found)puts("No submitted exam results yet.");
}

/* Provides the Student dashboard and its examination-related actions. */
void student_dashboard(const User *u) {
    char c[16];
    for(;;) {
        section_color("STUDENT DASHBOARD", role_color("STUDENT"));
        print_centered("1. View Published Exams");
        print_centered("2. Take Official Exam");
        print_centered("3. Personal Practice Hub");
        print_centered("4. View My Results");
        print_centered("0. Logout");
        read_line("Choice: ", c, sizeof c);
        if(!strcmp(c, "1"))list_exams(1);
        else if(!strcmp(c, "2"))take_exam(u, 0);
        else if(!strcmp(c, "3")) {
            puts("Practice Hub: attempt a published question set without affecting official results.");
            take_exam(u, 1);
        } else  if(!strcmp(c, "4"))student_results(u);
        else if(!strcmp(c, "0"))return;
        else ui_warning("That option is not available. Please choose one from the menu.");
    }
}
