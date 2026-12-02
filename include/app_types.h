#ifndef APP_TYPES_H
#define APP_TYPES_H

#include "storage.h"

#define MAX_EXAMS 100
#define MAX_QUESTIONS 1000
#define MAX_TEXT 256
#define ANSWER_CAP 128
#define MAX_LOGIN_ATTEMPTS 3

/* Publication states persisted in the active/status column of exams.csv. */
#define EXAM_STATUS_DRAFT 0
#define EXAM_STATUS_PUBLISHED 1
#define EXAM_STATUS_PENDING 2

typedef struct {
    int id;
    int duration;
    int active;
    char title[100];
    char course[80];
    char teacher[EMAIL_SIZE];
} Exam;

typedef struct {
    int id;
    int exam_id;
    int marks;
    int suggested;
    char text[MAX_TEXT];
    char opt[4][160];
    char correct;
} Question;

typedef struct {
    char email[EMAIL_SIZE];
    int exam_id;
    long start;
    long deadline;
    int submitted;
    char answers[ANSWER_CAP];
} Attempt;

#endif
