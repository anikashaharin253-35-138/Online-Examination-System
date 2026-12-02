#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <sys/stat.h>
#ifndef _WIN32
#include <sys/ioctl.h>
#include <unistd.h>
#endif
#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#endif
#include "app.h"

/* ANSI colours are supported by VS Code Terminal on macOS, Linux and modern Windows. */
#define UI_RESET  "\033[0m"
#define UI_CYAN   "\033[36m"
#define UI_BLUE   "\033[34m"
#define UI_GREEN  "\033[32m"
#define UI_YELLOW "\033[33m"
#define UI_RED    "\033[31m"
#define UI_MAGENTA "\033[35m"
#define UI_BOLD   "\033[1m"
const char *role_color(const char *role) {
    if (role && strcmp(role, "STUDENT") == 0) return UI_CYAN;
    if (role && strcmp(role, "TEACHER") == 0) return UI_BLUE;
    if (role && strcmp(role, "ADMIN") == 0) return UI_MAGENTA;
    if (role && strcmp(role, "DEPT_COORDINATOR") == 0) return UI_YELLOW;
    return UI_CYAN;
}
void ui_success(const char *message) { printf("%s[ SUCCESS ]%s %s\n", UI_GREEN, UI_RESET, message); }
void ui_error(const char *message) { printf("%s[ ERROR ]%s %s\n", UI_RED, UI_RESET, message); }
void ui_warning(const char *message) { printf("%s[ NOTICE ]%s %s\n", UI_YELLOW, UI_RESET, message); }
void ui_info(const char *message) { printf("%s[ INFO ]%s %s\n", UI_CYAN, UI_RESET, message); }
static int replace_data_file(const char *temporary, const char *destination)  {
    #ifdef _WIN32
    return MoveFileExA(temporary, destination, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
    #else
    return rename(temporary, destination) == 0;
    #endif
}
/* Center headings in the available terminal width (fallback: 80 columns). */
/* Determines the available terminal width and centers headings. */
static int terminal_width(void) {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (out != INVALID_HANDLE_VALUE && GetConsoleScreenBufferInfo(out, &info))
        return (int)(info.srWindow.Right - info.srWindow.Left + 1);
#else
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0)
        return (int)ws.ws_col;
#endif
    return 80;
}
void print_centered(const char *text) {
    int width = terminal_width();
    int len = (int)strlen(text);
    int left = (width > len) ? (width - len) / 2 : 0;
    printf("%*s%s\n", left, "", text);
}
void section_color(const char *s, const char *color) {
    char line[64];
    memset(line, '=', 60);
    line[60] = '\0';
    putchar('\n');
    printf("%s", color ? color : UI_CYAN);
    print_centered(line);
    print_centered(s);
    print_centered(line);
    printf("%s", UI_RESET);
}
void section(const char *s) { section_color(s, UI_CYAN); }
/* Account forms accept 0 at text/password prompts to return to the main menu. */
int back_to_main_menu = 0;
/* Returns to the main menu when the user enters zero at a form prompt. */
int read_line_back(const char *prompt, char *buffer, size_t size) {
    read_line(prompt, buffer, size);
    if (strcmp(buffer, "0") == 0) {
        back_to_main_menu = 1;
        puts("\nReturning to Main Menu...");
        return 0;
    }
    return 1;
}
int read_secret_back(const char *prompt, char *buffer, size_t size) {
    read_secret(prompt, buffer, size);
    if (strcmp(buffer, "0") == 0) {
        back_to_main_menu = 1;
        puts("\nReturning to Main Menu...");
        return 0;
    }
    return 1;
}
/* Requests confirmation before saving or updating account information. */
int confirm_action(const char *title, const char *detail, const char *question) {
    char choice[16];
    section(title);
    if (detail && *detail) print_centered(detail);
    ui_warning(question);
    for (;;) {
        puts("  1. Confirm");
        puts("  0. Cancel and return to Main Menu");
        if (!read_line_back("Choice: ", choice, sizeof choice)) return 0;
        if (strcmp(choice, "1") == 0) return 1;
        if (strcmp(choice, "0") == 0) {
            back_to_main_menu = 1;
            ui_info("No changes were saved. Returning to Main Menu...");
            return 0;
        }
        ui_warning("Please choose 1 to confirm or 0 to cancel.");
    }
}
void ui_welcome(const char *role, const char *name) {
    const char *color = role_color(role);
    if (strcmp(role, "STUDENT") == 0) {
        printf("\n%s%sWelcome, %s!%s\n", color, UI_BOLD, name, UI_RESET);
        ui_info("Your learning space is ready. Have a productive session!");
    } else if (strcmp(role, "TEACHER") == 0) {
        printf("\n%s%sWelcome, %s.%s\n", color, UI_BOLD, name, UI_RESET);
        ui_info("Your teaching workspace is ready. Thank you for guiding learners.");
    } else if (strcmp(role, "DEPT_COORDINATOR") == 0) {
        printf("\n%s%sWelcome, %s.%s\n", color, UI_BOLD, name, UI_RESET);
        ui_info("Department coordination access verified.");
    } else {
        printf("\n%s%sWelcome, %s.%s\n", color, UI_BOLD, name, UI_RESET);
        ui_info("Administrator access verified. Manage the system responsibly.");
    }
}
void trim_lower(char *s)
{
    int i;

    for (i = 0; s[i] != '\0'; i++)
    {
        s[i] = (char)tolower((unsigned char)s[i]);
    }
}
int safe(const char *text)
{
    /* CSV fields cannot contain commas, pipes, or line breaks. */
    return text[0] != '\0' &&
           strchr(text, ',') == NULL &&
           strchr(text, '|') == NULL &&
           strchr(text, '\n') == NULL &&
           strchr(text, '\r') == NULL;
}

/* Reads and confirms a password without displaying its characters. */
int get_password(char *password, size_t size)
{
    char message[256];
    while (1) {
        if (!read_secret_back("Password (0 = Main Menu): ", password, size)) return 0;
        if (!password_strength_errors(password, message, sizeof(message))) return 1;
        printf("Password must contain: %s\n", message);
    }
}
int confirm_password(const char *password)
{
    char confirm[128];
    while (1) {
        if (!read_secret_back("Confirm password (0 = Main Menu): ", confirm, sizeof(confirm))) return 0;
        if (strcmp(password, confirm) == 0) return 1;
        ui_warning("Those passwords do not match. Please enter them again.");
    }
}





/* Shared exam and question storage operations. */
int next_id(const char *path) {
    FILE *f=fopen(path, "r");
    char b[2048];
    int max=0;
    if(!f)return 1;
    while(fgets(b, sizeof b, f)) {
        int id=atoi(b);
        if(id>max)max=id;
    }
    fclose(f);
    return max+1;
}
/* Loads exam metadata records from exams.csv. */
int load_exams(Exam *a) {
    FILE *f=fopen("data/exams.csv", "r");
    char b[512];
    int n=0;
    if(!f)return 0;
    while(n<MAX_EXAMS&&fgets(b, sizeof b, f)) {
        Exam e={0};
        char *p=strchr(b, ',');
        if(!p)continue;
        *p++=0;
        e.id=atoi(b);
        char *q=strchr(p, ',');
        if(!q)continue;
        *q++=0;
        snprintf(e.title, sizeof e.title, "%s", p);
        p=q;
        q=strchr(p, ',');
        if(!q)continue;
        *q++=0;
        snprintf(e.course, sizeof e.course, "%s", p);
        p=q;
        q=strchr(p, ',');
        if(!q)continue;
        *q++=0;
        e.duration=atoi(p);
        p=q;
        q=strchr(p, ',');
        if(!q)continue;
        *q++=0;
        e.active=atoi(p);
        p=q;
        p[strcspn(p, "\r\n")]=0;
        snprintf(e.teacher, sizeof e.teacher, "%s", p);
        a[n++]=e;
    }
    fclose(f);
    return n;
}
/* Loads MCQ records from questions.csv. */
int load_questions(Question *a) {
    FILE *f=fopen("data/questions.csv", "r");
    char b[1200];
    int n=0;
    if(!f)return 0;
    while(n<MAX_QUESTIONS&&fgets(b, sizeof b, f)) {
        Question q={0};
        char *v[11], *p=b;
        int k=0;
        while(k<11) {
            v[k++]=p;
            p=strchr(p, ',');
            if(!p)break;
            *p++=0;
        }
        if(k<10)continue;
        q.id=atoi(v[0]);
        q.exam_id=atoi(v[1]);
        snprintf(q.text, sizeof q.text, "%s", v[2]);
        for(int j=0;j<4;j++)snprintf(q.opt[j], sizeof q.opt[j], "%s", v[3+j]);
        q.correct=(char)toupper((unsigned char)v[7][0]);
        q.marks=atoi(v[8]);
        q.suggested=atoi(v[9]);
        a[n++]=q;
    }
    fclose(f);
    return n;
}
int save_exam(const Exam *e) {
    FILE *f=fopen("data/exams.csv", "a");
    if(!f)return 0;
    int ok=fprintf(f, "%d,%s,%s,%d,%d,%s\n", e->id, e->title, e->course, e->duration, e->active, e->teacher)>0;
    return fclose(f)==0&&ok;
}
int save_question(const Question *q) {
    FILE *f=fopen("data/questions.csv", "a");
    if(!f)return 0;
    int ok=fprintf(f, "%d,%d,%s,%s,%s,%s,%s,%c,%d,%d\n", q->id, q->exam_id, q->text, q->opt[0], q->opt[1], q->opt[2], q->opt[3], q->correct, q->marks, q->suggested)>0;
    return fclose(f)==0&&ok;
}
/* Rewrite exam metadata through a temporary file to avoid partial CSV updates. */
int save_all_exams(const Exam *exams, int count) {
    FILE *file = fopen("data/exams.tmp", "w");
    if (file == NULL) return 0;

    for (int i = 0; i < count; i++) {
        if (fprintf(file, "%d,%s,%s,%d,%d,%s\n",
                    exams[i].id, exams[i].title, exams[i].course,
                    exams[i].duration, exams[i].active, exams[i].teacher) < 0) {
            fclose(file);
            remove("data/exams.tmp");
            return 0;
        }
    }

    if (fclose(file) != 0) {
        remove("data/exams.tmp");
        return 0;
    }

    return replace_data_file("data/exams.tmp", "data/exams.csv");
}
int count_exam_questions(int exam_id) {
    Question q[MAX_QUESTIONS];
    int n=load_questions(q), c=0;
    for(int i=0;i<n;i++)if(q[i].exam_id==exam_id)c++;
    return c;
}
void list_exams(int published_only) {
    Exam e[MAX_EXAMS];
    int n=load_exams(e);
    puts("\nID   COURSE              EXAM                         TIME   STATUS");
    puts("-----------------------------------------------------------------------");
    int shown=0;
    for(int i=0;i<n;i++)if(!published_only||e[i].active==EXAM_STATUS_PUBLISHED) {
        printf("%-4d %-19.19s %-28.28s %-6d %s\n", e[i].id, e[i].course, e[i].title, e[i].duration, e[i].active==EXAM_STATUS_PUBLISHED?"Published":e[i].active==EXAM_STATUS_PENDING?"Pending Approval":"Draft");
        shown++;
    }
    if(!shown)puts("No exams found.");
}

/* Shared examination engine: attempts, autosave, and result calculation. */
/* Loads in-progress and submitted exam attempts from CSV storage. */
static int read_attempts(Attempt *a) {
    FILE *f=fopen("data/attempts.csv", "r");
    char b[1024];
    int n=0;
    if(!f)return 0;
    while(n<500&&fgets(b, sizeof b, f)) {
        Attempt x={0};
        char *v[6], *p=b;
        int k=0;
        while(k<6) {
            v[k++]=p;
            p=strchr(p, ',');
            if(!p)break;
            *p++=0;
        }
        if(k<6)continue;
        snprintf(x.email, sizeof x.email, "%s", v[0]);
        x.exam_id=atoi(v[1]);
        x.start=atol(v[2]);
        x.deadline=atol(v[3]);
        x.submitted=atoi(v[4]);
        snprintf(x.answers, sizeof x.answers, "%s", v[5]);
        x.answers[strcspn(x.answers, "\r\n")]=0;
        a[n++]=x;
    }
    fclose(f);
    return n;
}
static int write_attempts(Attempt *a, int n) {
    FILE *f=fopen("data/attempts.tmp", "w");
    if(!f)return 0;
    for(int i=0;i<n;i++)if(fprintf(f, "%s,%d,%ld,%ld,%d,%s\n", a[i].email, a[i].exam_id, a[i].start, a[i].deadline, a[i].submitted, a[i].answers)<0) {
        fclose(f);
        remove("data/attempts.tmp");
        return 0;
    }
    if(fclose(f)!=0) {
        remove("data/attempts.tmp");
        return 0;
    }
    return replace_data_file("data/attempts.tmp", "data/attempts.csv");
}
/* Calculates and stores the official MCQ examination result. */
static void save_result(const User *u, const Exam *e, Question *qs,
                        int qn, const char *answers)
{
    int score = 0;
    int total = 0;
    int answer_index = 0;

    /* Calculate the total marks and the student's score. */
    for (int i = 0; i < qn; i++)
    {
        if (qs[i].exam_id == e->id)
        {
            total += qs[i].marks;

            if (answers[answer_index] == qs[i].correct)
            {
                score += qs[i].marks;
            }

            answer_index++;
        }
    }

    /* Save the result in the CSV file. */
    FILE *f = fopen("data/results.csv", "a");

    if (f == NULL)
    {
        puts("Could not save the result.");
        return;
    }

    int write_ok = fprintf(f, "%s,%d,%d,%d,%ld\n",
                           u->email, e->id, score, total, (long)time(NULL)) >= 0;
    if (fclose(f) != 0) write_ok = 0;
    if (!write_ok) {
        ui_error("The result could not be written to results.csv.");
        return;
    }

    printf("\nRESULT: %d / %d marks\n", score, total);
}

void take_exam(const User *u, int practice) {
    Exam ex[MAX_EXAMS];
    Question all[MAX_QUESTIONS], qs[MAX_QUESTIONS];
    Attempt at[500];
    int en=load_exams(ex), qn=load_questions(all), an=read_attempts(at), qi=0, ei=-1, ai=-1;
    char b[32];
    list_exams(1);
    read_line("Enter exam ID (0 to cancel): ", b, sizeof b);
    int id=atoi(b);
    if(!id)return;
    for(int i=0;i<en;i++)if(ex[i].id==id&&ex[i].active==EXAM_STATUS_PUBLISHED)ei=i;
    if(ei<0) {
        puts("Published exam not found.");
        return;
    }
    for(int i=0;i<qn;i++)if(all[i].exam_id==id)qs[qi++]=all[i];
    if(!qi) {
        puts("This exam has no questions.");
        return;
    }
    if(qi>=ANSWER_CAP) {
        puts("This exam exceeds the current 127-question attempt limit.");
        return;
    }
    if(!practice) {
        for(int i=0;i<an;i++)if(at[i].exam_id==id&&!strcmp(at[i].email, u->email)) {
            if(at[i].submitted) {
                puts("You have already submitted this exam.");
                return;
            }
            ai=i;
            break;
        }
    }
    if(practice) {
        memset(&at[0], 0, sizeof at[0]);
        ai=0;
        at[0].start=time(NULL);
        at[0].deadline=at[0].start+ex[ei].duration*60;
        memset(at[0].answers, '-', qi);
        at[0].answers[qi]='\0';
    } else  if(ai<0) {
        if(an>=500) {
            puts("Attempt storage is full.");
            return;
        }
        ai=an++;
        memset(&at[ai], 0, sizeof at[ai]);
        snprintf(at[ai].email, sizeof at[ai].email, "%s", u->email);
        at[ai].exam_id=id;
        at[ai].start=time(NULL);
        at[ai].deadline=at[ai].start+ex[ei].duration*60;
        memset(at[ai].answers, '-', qi);
        at[ai].answers[qi]='\0';
        if(!write_attempts(at, an)) {
            puts("Could not create exam attempt.");
            return;
        }
    }
    if(!practice&&at[ai].deadline<=time(NULL)) {
        at[ai].submitted=1;
        if (!write_attempts(at, an)) {
            ui_error("The expired attempt could not be marked as submitted. Check storage permissions.");
            return;
        }
        save_result(u, &ex[ei], qs, qi, at[ai].answers);
        puts("The exam deadline has passed. The attempt was automatically submitted.");
        return;
    }
    section(practice?"PRACTICE SESSION":"OFFICIAL EXAM");
    printf("%s | %s | Duration: %d minutes\n", ex[ei].title, ex[ei].course, ex[ei].duration);
    puts("Commands: A/B/C/D = answer, N = next, P = previous, R = mark review, S = submit");
    int review[ANSWER_CAP]={0};
    int cur=0;
    long question_start=time(NULL);
    while(1) {
        long now=time(NULL);
        if(!practice&&now>=at[ai].deadline) {
            puts("\nTime is over. Automatically submitting your answers.");
            break;
        }
        int remain=(int)(at[ai].deadline-now);
        printf("\nQuestion %d/%d | Marks: %d | Suggested: %d sec", cur+1, qi, qs[cur].marks, qs[cur].suggested);
        if(!practice)printf(" | Remaining: %02d:%02d", remain/60, remain%60);
        printf("\n%s\nA) %s\nB) %s\nC) %s\nD) %s\n", qs[cur].text, qs[cur].opt[0], qs[cur].opt[1], qs[cur].opt[2], qs[cur].opt[3]);
        printf("Saved answer: %c | Review: %s\n", at[ai].answers[cur]=='-'?'-':at[ai].answers[cur], review[cur]?"Yes":"No");
        char cmd[32];
        read_line("Your action: ", cmd, sizeof cmd);
        char c=(char)toupper((unsigned char)cmd[0]);
        if(c>='A'&&c<='D'&&cmd[1]=='\0') {
            at[ai].answers[cur]=c;
            if(!practice&&!write_attempts(at, an)) {
                puts("Warning: answer could not be saved. Stop and check storage permissions.");
                return;
            }
            long spent=time(NULL)-question_start;
            if(spent>qs[cur].suggested)printf("Time monitor: you spent %ld sec; suggested time was %d sec. Consider moving on.\n", spent, qs[cur].suggested);
            if(cur<qi-1)cur++;
            question_start=time(NULL);
        } else  if(c=='N') {
            if(cur<qi-1)cur++;
            question_start=time(NULL);
        } else  if(c=='P') {
            if(cur>0)cur--;
            question_start=time(NULL);
        } else  if(c=='R') {
            review[cur]=!review[cur];
            printf("Question %s for review.\n", review[cur]?"marked":"unmarked");
        } else  if(c=='S') {
            char confirm[8];
            read_line("Submit now? (y/n): ", confirm, sizeof confirm);
            if(confirm[0] == 'y' || confirm[0] == 'Y') break;
        } else  puts("Invalid command. Use A-D, N, P, R or S.");
    }
    if(!practice) {
        at[ai].submitted=1;
        if(!write_attempts(at, an)) {
            puts("Could not save submission status. Contact Admin.");
            return;
        }
        save_result(u, &ex[ei], qs, qi, at[ai].answers);
    } else  {
        int score=0, total=0;
        for(int i=0;i<qi;i++) {
            total+=qs[i].marks;
            if(at[ai].answers[i]==qs[i].correct)score+=qs[i].marks;
        }
        printf("\nPRACTICE SCORE: %d / %d\n", score, total);
        puts("Practice does not affect official exam results.");
    }
}
/* Application entry point: initializes storage and routes users by authenticated role. */

int main(void) {
    char c[16];
    #ifndef _WIN32
    /* New data files are private to the current macOS/Linux user. */
    umask(0077);
    #endif
    #ifdef _WIN32
    _mkdir("data");
    #else
    mkdir("data", 0700);
    chmod("data", 0700);
    chmod("data/users.csv", 0600);
    chmod("data/exams.csv", 0600);
    chmod("data/questions.csv", 0600);
    chmod("data/attempts.csv", 0600);
    chmod("data/results.csv", 0600);
    #endif
    if(!admin_exists())setup_admin();
    for(;;) {
        back_to_main_menu = 0;
        section("ONLINE EXAMINATION SYSTEM | DIU | C TERMINAL");
        print_centered("SELECT ACCOUNT ROLE");
        print_centered("1. Student");
        print_centered("2. Teacher");
        print_centered("3. Admin");
        print_centered("4. Department Coordinator");
        print_centered("");
        print_centered("5. Student Registration");
        print_centered("6. Forgot Student Password");
        print_centered("0. Exit");
        read_line("\nEnter choice: ", c, sizeof c);
        if(!strcmp(c, "1")||!strcmp(c, "2")||!strcmp(c, "3")||!strcmp(c, "4")) {
            const char *role = !strcmp(c, "1") ? "STUDENT" : !strcmp(c, "2") ? "TEACHER" : !strcmp(c, "3") ? "ADMIN" : "DEPT_COORDINATOR";
            User u;
            if(authenticate(role, &u)) {
                if(!strcmp(role, "STUDENT"))student_dashboard(&u);
                else if(!strcmp(role, "TEACHER"))teacher_dashboard(&u);
                else if(!strcmp(role, "ADMIN")) admin_dashboard();
                else coordinator_dashboard();
            }
        } else if(!strcmp(c, "5"))register_student();
        else if(!strcmp(c, "6"))forgot_student_password();
        else if(!strcmp(c, "0")) {
            ui_success("Thank you for using the Online Examination System. See you next time!");
            break;
        } else ui_warning("Please select a valid menu option (0-6).");
    }
    return 0;
}
