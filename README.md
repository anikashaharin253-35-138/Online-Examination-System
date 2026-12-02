# Online Examination System — C Terminal Edition

A local terminal-based academic prototype for the DIU Software Development Capstone Project. It uses C, standard file handling, and PBKDF2-HMAC-SHA256 password hashing. It is designed to demonstrate the main examination workflow without requiring a web server or MySQL.

## Implemented features

### Authentication and roles
- First-run setup creates the primary Admin account (there are no hard-coded default credentials).
- Role selection at the main menu: Student, Teacher, Admin, or Department Coordinator.
- Student self-registration using a valid `@diu.edu.bd` email.
- Teacher accounts are created by Admin; public teacher registration is not available.
- Password policy: 8+ characters, uppercase, lowercase, number, and special character.
- Passwords and student recovery answers are stored as salted PBKDF2-HMAC-SHA256 hashes, not plaintext.
- Hidden password input in an interactive terminal, duplicate-email prevention, and three login attempts.
- Student password recovery through a security question. Admin can activate/suspend non-admin accounts.

### Teacher
- Create an exam as a draft.
- Add MCQ questions with four options, correct option, marks, and suggested time.
- Submit an exam for Department Coordinator approval after adding at least one question.
- A teacher can add questions only to their own Draft exams; submitted or published exams are locked against further question changes.
- Only Draft exams can be submitted for approval; a pending or published exam cannot be resubmitted.

### Student
- View published exams and take an official exam.
- Navigate with `N` (next), `P` (previous), and mark/unmark a question with `R`.
- Select A/B/C/D answers; each selected answer is saved immediately to the local attempt file.
- Resume an unfinished attempt with saved answers and the original deadline after restarting the application.
- Deadline-based timer and automatic submission when time expires.
- One official attempt per student per exam; duplicate submissions are blocked.
- Automatic MCQ marking and result history.
- Practice mode using published exam question sets; practice scores do not change official results.
- A suggested-time reminder when an answer is selected after spending longer than the question's suggested time.

### Admin
- Create Teacher and Department Coordinator accounts.
- View registered accounts and their roles/status.
- Activate or suspend Student/Teacher accounts.
- View all exams.

## Build and run

### macOS (Apple Silicon or Intel)
1. Install Xcode Command Line Tools if needed: `xcode-select --install`.
2. Open Terminal in this project folder.
3. Run:

```sh
make clean
make
./online_exam
```

macOS uses its built-in CommonCrypto APIs for password hashing and secure random salts.

### Linux
Install a C compiler, `make`, and OpenSSL development headers, then run:

```sh
make clean
make
./online_exam
```

### Windows
Use MSYS2/MinGW-w64 with GCC and make. Build with `make`, then run `./online_exam.exe`. The Windows build uses BCrypt.

**Important:** Run the executable from the project root folder. The program stores data in the relative `data/` directory.

## First run

On the first launch, the program asks you to create the primary Admin account. Keep that credential safe. Log in as Admin and create Teacher accounts. Students can register themselves from the main menu.

## Local data files

- `data/users.csv` — account profile, role, account status, password salt/hash, and student recovery hash.
- `data/exams.csv` — exam metadata.
- `data/questions.csv` — MCQ question bank.
- `data/attempts.csv` — active/submitted attempts and saved answers.
- `data/results.csv` — official exam results.

These are local text-based database files for a coursework prototype. Do not manually edit them while the program is running. Back up the `data/` folder before moving or updating the project. Never commit real student credentials or data to a public repository.

## Current scope and limitations

- This is a **local C terminal application**, not a networked online exam server. Multiple computers cannot share live exam data.
- The exam engine currently supports MCQ questions only.
- The Practice Hub currently reuses published MCQ question sets. It is not yet a fully independent personal question bank with topic tagging or custom question uploads.
- Resume/recovery is local to the same project data folder and preserves saved answers and the original deadline. It does not currently preserve the exact question-navigation position or review flags.
- The suggested-time monitor is advisory and based on time spent between question display and answer selection; it cannot distinguish thinking from inactivity.
- No image/PDF upload, handwritten-answer OCR, AI generation/grading, cloud synchronization, or web interface is included in this C version. Those belong to the separately approved Full-Stack phase.
- This is an academic prototype, not a production examination or authentication service. Production use would require server-side access control, audit logging, stronger recovery controls, concurrency protection, backups, and security review.

## Demo sequence for presentation

1. Launch and create the first Admin account.
2. Log in as Admin and create a Teacher account.
3. Register a Student account.
4. Log in as Teacher; create an exam, add MCQs, and submit it for Coordinator approval.
5. Log in as Department Coordinator; review and approve the pending exam.
6. Log in as Student; view the published exam, answer questions, and submit.
7. View the result and demonstrate the Practice Hub.
8. Optionally demonstrate an unfinished attempt being resumed after closing and reopening the program.


## CSV storage and password security

All application records are stored in comma-separated CSV files under `data/`: `users.csv`, `exams.csv`, `questions.csv`, `attempts.csv`, and `results.csv`. To keep this beginner-friendly CSV implementation reliable, text inputs reject commas and the pipe character.

Passwords are **not stored as readable text and are not reversibly encrypted**. Each password is processed with PBKDF2-HMAC-SHA256 using a unique random salt (200,000 iterations); only the salt and derived hash are stored in `users.csv`. This is safer for password storage than reversible encryption. On macOS/Linux, the application creates the data folder with owner-only permissions and CSV files with owner-only read/write permissions. This protects against other local user accounts, but it cannot protect the CSV from someone who has access to the same macOS user account or administrator privileges.

Password characters are hidden while typing in an interactive terminal.

## Four-role access model (Finalization update)

The terminal edition now recognizes four independent roles:

- **Student**: registers, signs in, takes published exams, uses the practice hub, and views results.
- **Teacher**: creates exams, adds MCQ questions, and submits completed exams for publication review.
- **Admin**: manages user accounts and account status, and creates Teacher and Department Coordinator accounts.
- **Department Coordinator**: reviews pending exams and approves eligible exams for publication.

### Exam publication workflow

Exam status is stored in the existing `active` column in `data/exams.csv`:

- `0` = Draft
- `2` = Pending Department Coordinator approval
- `1` = Published

A Teacher must add at least one question before submitting an exam for approval. Students can see and attempt only exams with Published status; Draft and Pending exams remain hidden. The Department Coordinator can approve a pending exam after confirming that it contains questions.

This role model is intended to remain the shared baseline for the later full-stack version. The web edition can add capabilities such as descriptive answers and image/PDF answer uploads without changing the responsibilities of these four roles.


## Source Code Modules

- `user.c`: shared login/authentication, Student registration, password recovery, and initial Admin setup.
- `student.c`: Student dashboard and Student-specific actions.
- `teacher.c`: exam creation, MCQ management, and submission for approval.
- `admin.c`: account creation, activation/suspension, and system administration.
- `coordinator.c`: Department Coordinator review and exam publication approval.
- `main.c`: shared terminal interface, exam engine, CSV exam/question operations, and application routing.
- `storage.c`, `security.c`, `validation.c`: persistent storage, password security, and input validation.

All role modules share the declarations in `include/app.h` and common data structures/status constants in `include/app_types.h`.

## Automated regression test

After building the project, run the integration test from the project root:

```sh
make test
```

The C test harness builds the application and exercises first-run setup, all four roles, exam creation, pending-exam visibility, approval, autosave/resume, official scoring, duplicate-attempt prevention, Practice Hub isolation, and password-hash storage. It uses a temporary data directory and does not modify your real `data/` records.


## CSV Data Dictionary

See `docs/CSV_DATA_DICTIONARY.md` for the exact column order and status codes for every CSV file. The CSV files are headerless in this terminal edition; the data dictionary is the authoritative column-name reference. This keeps the existing parsers simple while making records inspectable in spreadsheet software.
