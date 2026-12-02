#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include "app.h"

/* Teacher module: creates exams, manages MCQs, and submits exams for review. */

/* Creates a new exam and stores it initially with Draft status. */
void teacher_create_exam(const User *u) {
    Exam e={0};
    Exam existing[MAX_EXAMS];
    char b[32];
    if (load_exams(existing) >= MAX_EXAMS) {
        ui_error("The exam limit has been reached. No additional exam can be created.");
        return;
    }
    section("CREATE EXAM");
    e.id=next_id("data/exams.csv");
    for(;;) {
        read_line("Exam title: ", e.title, sizeof e.title);
        if(safe(e.title))break;
        puts("Title is required; commas and | are not allowed.");
    }
    for(;;) {
        read_line("Course code/name: ", e.course, sizeof e.course);
        if(safe(e.course))break;
        puts("Course is required.");
    }
    for(;;) {
        read_line("Duration in minutes (1-300): ", b, sizeof b);
        e.duration=atoi(b);
        if(e.duration>=1&&e.duration<=300)break;
        puts("Enter a number from 1 to 300.");
    }
    strcpy(e.teacher, u->email);
    e.active=EXAM_STATUS_DRAFT;
    if(save_exam(&e))printf("Exam created as Draft. Exam ID: %d\n", e.id);
    else puts("Could not save exam.");
}

/* Adds an MCQ, its four options, correct answer, and mark allocation. */
void teacher_add_question(const User *teacher) {
    Exam e[MAX_EXAMS];
    Question q={0};
    Question existing_questions[MAX_QUESTIONS];
    char b[32];
    int n=load_exams(e);
    list_exams(0);
    read_line("Exam ID: ", b, sizeof b);
    q.exam_id=atoi(b);
    int found=0;
    for(int i=0;i<n;i++)if(e[i].id==q.exam_id) {
        found=1;
        if(strcmp(e[i].teacher, teacher->email)!=0) {
            puts("You can only add questions to your own exams.");
            return;
        }
        if (e[i].active != EXAM_STATUS_DRAFT) {
            puts("Questions can only be added while the exam is in Draft status.");
            return;
        }
    }
    if(!found) {
        puts("Invalid exam ID.");
        return;
    }
    if (load_questions(existing_questions) >= MAX_QUESTIONS) {
        puts("The question storage limit has been reached.");
        return;
    }
    q.id=next_id("data/questions.csv");
    for(;;) {
        read_line("Question text: ", q.text, sizeof q.text);
        if(safe(q.text))break;
        puts("Question cannot be empty or contain commas or |.");
    }
    for(int i=0;i<4;i++) {
        char prompt[32];
        snprintf(prompt, sizeof prompt, "Option %c: ", 'A'+i);
        for(;;) {
            read_line(prompt, q.opt[i], sizeof q.opt[i]);
            if(safe(q.opt[i]))break;
            puts("Option required; commas and | are not allowed.");
        }
    }
    for(;;) {
        read_line("Correct option (A/B/C/D): ", b, sizeof b);
        q.correct=(char)toupper((unsigned char)b[0]);
        if(q.correct>='A'&&q.correct<='D'&&b[1]=='\0')break;
        puts("Choose A, B, C or D.");
    }
    for(;;) {
        read_line("Marks (1-100): ", b, sizeof b);
        q.marks=atoi(b);
        if(q.marks>=1&&q.marks<=100)break;
        puts("Enter 1-100.");
    }
    for(;;) {
        read_line("Suggested time in seconds (10-3600): ", b, sizeof b);
        q.suggested=atoi(b);
        if(q.suggested>=10&&q.suggested<=3600)break;
        puts("Enter 10-3600 seconds.");
    }
    if(save_question(&q))puts("Question saved successfully.");
    else puts("Could not save question.");
}

/* Changes the exam to Pending Approval after validating its question bank. */
void teacher_publish(const User *teacher) {
    Exam e[MAX_EXAMS];
    int n=load_exams(e);
    char b[32];
    list_exams(0);
    read_line("Exam ID to publish: ", b, sizeof b);
    int id=atoi(b), found=0;
    for(int i=0;i<n;i++)if(e[i].id==id) {
        found=1;
        if(strcmp(e[i].teacher, teacher->email)!=0) {
            puts("You can only publish your own exams.");
            return;
        }
        if (e[i].active != EXAM_STATUS_DRAFT) {
            puts("Only Draft exams can be submitted for approval.");
            return;
        }
        if(count_exam_questions(id)==0) {
            puts("Add at least one question before publishing.");
            return;
        }
        e[i].active=EXAM_STATUS_PENDING; /* The exam remains unavailable to Students until Coordinator approval. */
    }
    if(!found) {
        puts("Exam not found.");
        return;
    }
    if (!save_all_exams(e, n)) {
        ui_error("The exam could not be submitted. The existing exam file was preserved.");
        return;
    }
    ui_success("Exam submitted for Department Coordinator approval.");
}

/* Provides the Teacher dashboard and exam-authoring actions. */
void teacher_dashboard(const User *u) {
    char c[16];
    for(;;) {
        section_color("TEACHER DASHBOARD", role_color("TEACHER"));
        print_centered("1. Create Exam");
        print_centered("2. Add MCQ Question");
        print_centered("3. View Exams");
        print_centered("4. Publish Exam");
        print_centered("0. Logout");
        read_line("Choice: ", c, sizeof c);
        if(!strcmp(c, "1"))teacher_create_exam(u);
        else if(!strcmp(c, "2"))teacher_add_question(u);
        else if(!strcmp(c, "3"))list_exams(0);
        else if(!strcmp(c, "4"))teacher_publish(u);
        else if(!strcmp(c, "0"))return;
        else ui_warning("That option is not available. Please choose one from the menu.");
    }
}
