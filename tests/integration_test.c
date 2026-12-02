#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define OUTPUT_CAPACITY (256U * 1024U)
#define INPUT_CAPACITY  16384U

static char app_path[4096];

static void fail(const char *message)
{
    fprintf(stderr, "FAIL: %s\n", message);
    exit(EXIT_FAILURE);
}

static void require_text(const char *output, const char *expected, const char *label)
{
    if (strstr(output, expected) == NULL) {
        fprintf(stderr, "FAIL: %s\nExpected output: %s\n", label, expected);
        exit(EXIT_FAILURE);
    }
    printf("PASS: %s\n", label);
}

/* Runs the C application in an isolated working directory and captures its output. */
static char *run_application(const char *working_directory, const char *input)
{
    int input_pipe[2];
    int output_pipe[2];
    pid_t child;
    int status;
    size_t input_length = strlen(input);
    size_t written = 0;
    size_t output_length = 0;
    char *output = calloc(OUTPUT_CAPACITY, 1);

    if (output == NULL) fail("unable to allocate output buffer");
    if (pipe(input_pipe) != 0 || pipe(output_pipe) != 0) fail("pipe creation failed");

    child = fork();
    if (child < 0) fail("fork failed");

    if (child == 0) {
        close(input_pipe[1]);
        close(output_pipe[0]);
        if (chdir(working_directory) != 0) _exit(120);
        if (dup2(input_pipe[0], STDIN_FILENO) < 0) _exit(121);
        if (dup2(output_pipe[1], STDOUT_FILENO) < 0) _exit(122);
        close(input_pipe[0]);
        close(output_pipe[1]);
        execl(app_path, app_path, (char *)NULL);
        _exit(127);
    }

    close(input_pipe[0]);
    close(output_pipe[1]);

    while (written < input_length) {
        ssize_t count = write(input_pipe[1], input + written, input_length - written);
        if (count < 0) {
            if (errno == EINTR) continue;
            fail("failed to send test input to application");
        }
        written += (size_t)count;
    }
    close(input_pipe[1]);

    for (;;) {
        ssize_t count = read(output_pipe[0], output + output_length,
                             OUTPUT_CAPACITY - output_length - 1);
        if (count < 0) {
            if (errno == EINTR) continue;
            fail("failed to capture application output");
        }
        if (count == 0) break;
        output_length += (size_t)count;
        if (output_length >= OUTPUT_CAPACITY - 1) fail("application output exceeded test buffer");
    }
    close(output_pipe[0]);

    if (waitpid(child, &status, 0) < 0) fail("waitpid failed");
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr, "Application exited abnormally (status=%d).\n", status);
        fprintf(stderr, "%s\n", output);
        exit(EXIT_FAILURE);
    }
    return output;
}

/* Reads a generated CSV file for persistence and security assertions. */
static char *read_file(const char *path)
{
    FILE *file = fopen(path, "rb");
    long size;
    char *contents;

    if (file == NULL) fail("expected application data file was not created");
    if (fseek(file, 0, SEEK_END) != 0) fail("file seek failed");
    size = ftell(file);
    if (size < 0) fail("file size lookup failed");
    rewind(file);

    contents = calloc((size_t)size + 1, 1);
    if (contents == NULL) fail("file buffer allocation failed");
    if (fread(contents, 1, (size_t)size, file) != (size_t)size) fail("file read failed");
    fclose(file);
    return contents;
}

static void require_not_contains(const char *content, const char *unexpected, const char *label)
{
    if (strstr(content, unexpected) != NULL) {
        fprintf(stderr, "FAIL: %s\n", label);
        exit(EXIT_FAILURE);
    }
    printf("PASS: %s\n", label);
}

/* Confirms every non-empty CSV row has the documented number of columns. */
static void validate_csv_columns(const char *path, int expected_columns, const char *label)
{
    FILE *file = fopen(path, "r");
    char line[4096];
    int row = 0;

    if (file == NULL) fail("CSV file required for schema validation is missing");
    while (fgets(line, sizeof line, file) != NULL) {
        int columns = 1;
        if (strchr(line, '\n') == NULL && !feof(file))
            fail("CSV row exceeds the supported line length");
        if (line[0] == '\0' || line[0] == '\n' || line[0] == '\r') continue;
        for (char *p = line; *p != '\0'; p++)
            if (*p == ',') columns++;
        if (columns != expected_columns) {
            fprintf(stderr, "FAIL: %s row %d has %d columns; expected %d\n",
                    label, row + 1, columns, expected_columns);
            fclose(file);
            exit(EXIT_FAILURE);
        }
        if (strstr(line, "\\n") != NULL) {
            fclose(file);
            fail("CSV row contains a literal backslash-n instead of a line break");
        }
        row++;
    }
    fclose(file);
    if (row == 0) fail("CSV schema validation found no records");
    printf("PASS: %s column structure (%d columns per row)\n", label, expected_columns);
}

int main(int argc, char **argv)
{
    char temporary_template[] = "/tmp/oes-c-integration-XXXXXX";
    char *working_directory;
    char input[INPUT_CAPACITY];
    char data_path[4096];
    char file_path[4096];
    char *output;
    char *attempts_before;
    char *results_before;
    char *csv;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s /absolute/path/to/online_exam\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (strlen(argv[1]) >= sizeof(app_path)) fail("application path is too long");
    strcpy(app_path, argv[1]);

    working_directory = mkdtemp(temporary_template);
    if (working_directory == NULL) fail("unable to create temporary test directory");
    if (snprintf(data_path, sizeof(data_path), "%s/data", working_directory) >= (int)sizeof(data_path))
        fail("temporary data path is too long");
    if (mkdir(data_path, 0700) != 0) fail("unable to create temporary data directory");

    snprintf(input, sizeof(input),
        "Test Admin\nadmin@diu.edu.bd\nAdminPass1!\nAdminPass1!\n"
        "3\nadmin@diu.edu.bd\nAdminPass1!\n"
        "1\nTest Teacher\nteacher@diu.edu.bd\nTeacherPass1!\nTeacherPass1!\n1\n"
        "2\nTest Coordinator\ncoord@diu.edu.bd\nCoordPass1!\nCoordPass1!\n0\n"
        "5\nTest Student\nstudent@diu.edu.bd\nStudentPass1!\nStudentPass1!\n1\nblue\n1\n"
        "5\nTest Student Two\nstudent2@diu.edu.bd\nStudentPass2!\nStudentPass2!\n1\ngreen\n1\n"
        "2\nteacher@diu.edu.bd\nTeacherPass1!\n"
        "1\nRegression Exam\nSWE101\n30\n"
        "2\n1\nWhat is 2 + 2?\n3\n4\n5\n6\nB\n5\n60\n"
        "4\n1\n0\n");
    output = run_application(working_directory, input);
    require_text(output, "Admin account created successfully", "first-run Admin setup");
    require_text(output, "Teacher account created successfully", "Admin creates Teacher");
    require_text(output, "Department Coordinator account created successfully", "Admin creates Coordinator");
    require_text(output, "Your student account has been created", "Student registration");
    require_text(output, "Exam created as Draft", "Teacher creates exam");
    require_text(output, "Question saved successfully", "Teacher adds MCQ");
    require_text(output, "submitted for Department Coordinator approval", "Teacher submits exam");
    free(output);

    output = run_application(working_directory,
        "1\nstudent@diu.edu.bd\nStudentPass1!\n1\n0\n0\n");
    require_text(output, "No exams found.", "pending exam is hidden from Students");
    free(output);

    output = run_application(working_directory,
        "2\nteacher@diu.edu.bd\nTeacherPass1!\n2\n1\n0\n0\n");
    require_text(output, "Questions can only be added while the exam is in Draft status.",
                 "pending exam question editing is blocked");
    free(output);

    output = run_application(working_directory,
        "4\ncoord@diu.edu.bd\nCoordPass1!\n3\n1\n0\n0\n");
    require_text(output, "Exam approved and published", "Coordinator approves exam");
    free(output);
    snprintf(file_path, sizeof(file_path), "%s/exams.csv", data_path);
    validate_csv_columns(file_path, 6, "exams.csv");
    snprintf(file_path, sizeof(file_path), "%s/questions.csv", data_path);
    validate_csv_columns(file_path, 10, "questions.csv");

    output = run_application(working_directory,
        "1\nstudent@diu.edu.bd\nStudentPass1!\n2\n1\nB\n");
    require_text(output, "Saved answer: B", "official exam answer is captured");
    snprintf(file_path, sizeof(file_path), "%s/attempts.csv", data_path);
    csv = read_file(file_path);
    require_text(csv, ",0,B", "answer is autosaved to persistent storage");
    free(csv);
    free(output);

    output = run_application(working_directory,
        "1\nstudent@diu.edu.bd\nStudentPass1!\n2\n1\nS\ny\n4\n0\n0\n");
    require_text(output, "Saved answer: B", "unfinished attempt resumes with saved answer");
    require_text(output, "RESULT: 5 / 5 marks", "official result calculation");
    require_text(output, "Score: 5/5", "result history");
    free(output);

    snprintf(file_path, sizeof(file_path), "%s/attempts.csv", data_path);
    {
        FILE *attempt_file = fopen(file_path, "a");
        if (attempt_file == NULL) fail("unable to create expired-attempt fixture");
        if (fprintf(attempt_file, "student2@diu.edu.bd,1,100,101,0,B\n") < 0 ||
            fclose(attempt_file) != 0)
            fail("unable to write expired-attempt fixture");
    }
    output = run_application(working_directory,
        "1\nstudent2@diu.edu.bd\nStudentPass2!\n2\n1\n0\n0\n");
    require_text(output, "The exam deadline has passed", "expired attempt is automatically submitted");
    require_text(output, "RESULT: 5 / 5 marks", "expired attempt receives an official result");
    free(output);
    snprintf(file_path, sizeof(file_path), "%s/results.csv", data_path);
    csv = read_file(file_path);
    require_text(csv, "student2@diu.edu.bd,1,5,5", "expired attempt result is persisted");
    free(csv);

    snprintf(file_path, sizeof(file_path), "%s/attempts.csv", data_path);
    csv = read_file(file_path);
    require_text(csv, "student2@diu.edu.bd,1,100,101,1,B", "expired attempt status is persisted");
    free(csv);

    snprintf(file_path, sizeof(file_path), "%s/attempts.csv", data_path);
    validate_csv_columns(file_path, 6, "attempts.csv");
    snprintf(file_path, sizeof(file_path), "%s/results.csv", data_path);
    validate_csv_columns(file_path, 5, "results.csv");
    snprintf(file_path, sizeof(file_path), "%s/users.csv", data_path);
    validate_csv_columns(file_path, 9, "users.csv");

    snprintf(file_path, sizeof(file_path), "%s/results.csv", data_path);
    results_before = read_file(file_path);
    snprintf(file_path, sizeof(file_path), "%s/attempts.csv", data_path);
    attempts_before = read_file(file_path);

    output = run_application(working_directory,
        "1\nstudent@diu.edu.bd\nStudentPass1!\n3\n1\nB\nS\ny\n0\n0\n");
    require_text(output, "PRACTICE SCORE: 5 / 5", "Practice Hub scoring");
    free(output);

    snprintf(file_path, sizeof(file_path), "%s/results.csv", data_path);
    csv = read_file(file_path);
    if (strcmp(csv, results_before) != 0) fail("Practice Hub modified official results");
    free(csv);
    snprintf(file_path, sizeof(file_path), "%s/attempts.csv", data_path);
    csv = read_file(file_path);
    if (strcmp(csv, attempts_before) != 0) fail("Practice Hub modified official attempts");
    free(csv);
    free(results_before);
    free(attempts_before);
    printf("PASS: Practice Hub does not alter official attempts or results\n");

    output = run_application(working_directory,
        "1\nstudent@diu.edu.bd\nStudentPass1!\n2\n1\n0\n0\n");
    require_text(output, "already submitted this exam", "duplicate official attempt is blocked");
    free(output);

    snprintf(file_path, sizeof(file_path), "%s/users.csv", data_path);
    csv = read_file(file_path);
    require_not_contains(csv, "StudentPass1!", "plaintext password is not stored");
    free(csv);

    printf("\nALL C INTEGRATION TESTS PASSED\n");
    return EXIT_SUCCESS;
}
