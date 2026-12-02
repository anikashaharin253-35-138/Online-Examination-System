#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#endif
#include <errno.h>
#include <stdlib.h>
#include "storage.h"

/* User storage module: validates, reads, appends, and safely rewrites user CSV records. */
#define DB_PATH "data/users.csv"
#define TEMP_PATH "data/users.tmp"
/* Replaces a completed temporary file without exposing a partially written destination. */
static int replace_data_file(const char *temporary, const char *destination)  {
    #ifdef _WIN32
    return MoveFileExA(temporary, destination, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
    #else
    return rename(temporary, destination) == 0;
    #endif
}
/* Creates the private data directory and applies owner-only permissions on POSIX systems. */
static void ensure_data_directory(void)  {
    #ifdef _WIN32
    if (_mkdir("data") != 0 && errno != EEXIST) perror("data directory");
    #else
    if (mkdir("data", 0700) != 0 && errno != EEXIST) perror("data directory");
    (void)chmod("data", 0700);
    (void)chmod(DB_PATH, 0600);
    #endif
}
/* Parses one user record using the documented nine-column users.csv layout. */
static int read_user(FILE *fp, User *u)  {
    char line[1024], *p, *fields[9];
    int n=0;
    if (!fgets(line, sizeof line, fp)) return 0;
    line[strcspn(line, "\r\n")]='\0';
    p=line;
    while (n<9)  {
        fields[n++]=p;
        p=strchr(p, ',');
        if(!p) break;
        *p++='\0';
    }
    if (n<7) return -1;
    memset(u, 0, sizeof *u);
    snprintf(u->name, sizeof u->name, "%s", fields[0]);
    snprintf(u->email, sizeof u->email, "%s", fields[1]);
    snprintf(u->password_salt, sizeof u->password_salt, "%s", fields[2]);
    snprintf(u->password_hash, sizeof u->password_hash, "%s", fields[3]);
    snprintf(u->security_question, sizeof u->security_question, "%s", fields[4]);
    snprintf(u->answer_salt, sizeof u->answer_salt, "%s", fields[5]);
    snprintf(u->answer_hash, sizeof u->answer_hash, "%s", fields[6]);
    snprintf(u->role, sizeof u->role, "%s", n>=8?fields[7]:"STUDENT");
    u->active = n>=9 ? atoi(fields[8]) : 1;
    if (!u->role[0]) strcpy(u->role, "STUDENT");
    return 1;
}
/* Serializes one user record in the same stable column order. */
static int write_user(FILE *fp, const User *u)  {
    return fprintf(fp, "%s,%s,%s,%s,%s,%s,%s,%s,%d\n", u->name, u->email, u->password_salt, u->password_hash, u->security_question, u->answer_salt, u->answer_hash, u->role[0]?u->role:"STUDENT", u->active?1:0)>=0;
}
/* Looks up a unique account by its normalized email address. */
bool find_user_by_email(const char *email, User *out)  {
    FILE *fp;
    User u;
    ensure_data_directory();
    fp=fopen(DB_PATH, "r");
    if(!fp)return false;
    while(read_user(fp, &u)>0) if(strcmp(u.email, email)==0) {
        if(out)*out=u;
        fclose(fp);
        return true;
    }
    fclose(fp);
    return false;
}
/* Appends a new account after checking that its email is not already registered. */
bool append_user(const User *u)  {
    FILE *fp;
    ensure_data_directory();
    if(find_user_by_email(u->email, NULL))return false;
    fp=fopen(DB_PATH, "a");
    if(!fp)return false;
    #ifndef _WIN32
    (void)chmod(DB_PATH, 0600);
    #endif
    int ok=write_user(fp, u);
    if(fclose(fp)!=0)ok=0;
    return ok!=0;
}
/* Updates selected account fields through a temporary file and atomic replacement. */
static bool rewrite_user(const char *email, const char *salt, const char *hash, int active, int change_password, int change_active)  {
    FILE *in, *out;
    User u;
    int r, found=0, ok=1;
    ensure_data_directory();
    in=fopen(DB_PATH, "r");
    if(!in)return false;
    out=fopen(TEMP_PATH, "w");
    if(!out) {
        fclose(in);
        return false;
    }
    while((r=read_user(in, &u))>0) {
        if(strcmp(u.email, email)==0) {
            found=1;
            if(change_password) {
                snprintf(u.password_salt, sizeof u.password_salt, "%s", salt);
                snprintf(u.password_hash, sizeof u.password_hash, "%s", hash);
            }
            if(change_active)u.active=active;
        }
        if(!write_user(out, &u))ok=0;
    }
    if(r<0||ferror(in))ok=0;
    if(fclose(in)!=0)ok=0;
    if(fclose(out)!=0)ok=0;
    if(!found||!ok) {
        remove(TEMP_PATH);
        return false;
    }
    if(!replace_data_file(TEMP_PATH, DB_PATH)) {
        remove(TEMP_PATH);
        return false;
    }
    return true;
}
/* Replaces the stored password salt and hash after successful recovery. */
bool update_user_password(const char *e, const char *s, const char *h) {
    return rewrite_user(e, s, h, 0, 1, 0);
}
/* Changes whether an account is allowed to authenticate. */
bool update_user_status(const char *e, int a) {
    return rewrite_user(e, NULL, NULL, a, 0, 1);
}
