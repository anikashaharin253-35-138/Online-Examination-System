# CSV Data Dictionary

The terminal application uses five comma-separated files in `data/`. Each row is one record. Files are intentionally headerless for the current parser; use the column order below when reviewing them in a spreadsheet. Do not edit these files while the application is running.

All text entered through the application is restricted from containing commas and line breaks so that each record remains a valid fixed-column CSV row. The pipe character is also rejected by the input validator.

## 1. `users.csv` — account records

| Column | Field | Meaning |
|---:|---|---|
| 1 | `name` | Account holder's full name |
| 2 | `email` | Unique DIU email address |
| 3 | `password_salt` | Random per-account salt, hexadecimal |
| 4 | `password_hash` | PBKDF2-HMAC-SHA256 password hash, hexadecimal |
| 5 | `security_question` | Student password-recovery question |
| 6 | `answer_salt` | Random salt for the recovery answer |
| 7 | `answer_hash` | PBKDF2-HMAC-SHA256 recovery-answer hash |
| 8 | `role` | `STUDENT`, `TEACHER`, `ADMIN`, or `DEPT_COORDINATOR` |
| 9 | `active` | `1` = active; `0` = suspended |

The password and recovery answer are not stored as plaintext. Salt and hash values are stored so the application can verify credentials without storing the original secret.

## 2. `exams.csv` — exam metadata

| Column | Field | Meaning |
|---:|---|---|
| 1 | `exam_id` | Unique numeric exam identifier |
| 2 | `title` | Exam title |
| 3 | `course` | Course code or course name |
| 4 | `duration_minutes` | Allowed exam duration |
| 5 | `status` | `0` = Draft; `2` = Pending Approval; `1` = Published |
| 6 | `teacher_email` | DIU email of the Teacher who owns the exam |

## 3. `questions.csv` — MCQ bank

| Column | Field | Meaning |
|---:|---|---|
| 1 | `question_id` | Unique numeric question identifier |
| 2 | `exam_id` | Exam to which the question belongs |
| 3 | `question_text` | Question statement |
| 4–7 | `option_a` … `option_d` | Four answer options |
| 8 | `correct_option` | Correct option letter: `A`, `B`, `C`, or `D` |
| 9 | `marks` | Marks awarded for a correct answer |
| 10 | `suggested_time_seconds` | Advisory time for the question |

The correct option is part of the local coursework prototype's question bank. A production web system must never send this field to a Student's browser before submission.

## 4. `attempts.csv` — exam attempt and autosave records

| Column | Field | Meaning |
|---:|---|---|
| 1 | `student_email` | Student who owns the attempt |
| 2 | `exam_id` | Exam being attempted |
| 3 | `start_unix` | Attempt start time as Unix seconds |
| 4 | `deadline_unix` | Absolute deadline as Unix seconds |
| 5 | `submitted` | `0` = in progress; `1` = submitted |
| 6 | `answers` | One character per question in question-file order; `A`–`D` for selected answers and `-` for unanswered questions |

The attempt file is rewritten through a temporary file and replacement operation when answers are saved. This reduces the chance of leaving a partially written attempt file after an interrupted write.

## 5. `results.csv` — official result history

| Column | Field | Meaning |
|---:|---|---|
| 1 | `student_email` | Student who submitted the exam |
| 2 | `exam_id` | Submitted exam |
| 3 | `score` | Marks earned |
| 4 | `total_marks` | Maximum marks for that exam |
| 5 | `submitted_unix` | Submission time as Unix seconds |

Practice Hub scores are displayed in the terminal and do not create official result rows.

## Review and backup guidance

- Open a copy of the CSV files in a spreadsheet application for assessment review; preserve the original files.
- Keep the exact column order. Reordering or deleting columns can make records unreadable to the current C parser.
- Back up the entire `data/` directory before moving the project or changing code.
- Do not publish real student names, emails, salts, hashes, security questions, answers, or exam content in a public repository.
- The current local terminal design is single-process coursework storage. It does not provide database transactions or safe concurrent writes from multiple computers.
