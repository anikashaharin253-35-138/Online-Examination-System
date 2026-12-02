# Full-Stack Migration Notes

The terminal edition is a local C prototype. Its role model and data relationships can be reused in a future web implementation, but the CSV files should be migrated into a relational database rather than used as the web application's live shared storage.

## Preserve the current domain model

| Current CSV concept | Suggested relational entity | Key relationships |
|---|---|---|
| `users.csv` | `users` | Unique email; role and account status |
| `exams.csv` | `exams` | `teacher_id` references `users.id`; publication status |
| `questions.csv` | `questions` | `exam_id` references `exams.id` |
| `attempts.csv` | `exam_attempts` | `student_id` and `exam_id` references |
| `results.csv` | `exam_results` | One official result per submitted attempt |

Recommended additional entities for the web milestone:

- `roles` and `permissions` if permissions need to become configurable.
- `courses`, `sections`, and `enrollments` to control which Students can access each exam.
- `exam_assignments` for exam availability windows and target groups.
- `attempt_answers` to store each answer independently instead of a positional answer string.
- `audit_logs` for account changes, exam publication, approvals, and result events.
- `practice_questions` and `practice_attempts` for a truly independent Practice Hub.

## Preserve the publication workflow

1. `DRAFT`: editable by the owning Teacher.
2. `PENDING_APPROVAL`: submitted and read-only to the Teacher.
3. `PUBLISHED`: approved by the Department Coordinator and available to eligible Students.
4. Consider `ARCHIVED` as a future state; do not overload the current three status values.

Enforce every transition on the server. Hiding a button in the browser is not authorization.

## Security requirements for the web version

- Hash passwords on the server with a modern password-hashing scheme and unique salts. Never send or store plaintext passwords.
- Never expose correct MCQ answers in Student-facing exam payloads. Evaluate answers on the server after submission.
- Enforce role permissions and ownership checks in every API endpoint.
- Use database transactions for exam submission, autosave, final submission, and result creation.
- Use HTTPS, secure session/token handling, rate limiting, and audit logs.
- Keep secrets and database credentials outside source control.
- Add concurrency controls so simultaneous requests cannot create duplicate attempts or overwrite newer answers.

## Suggested API boundaries

- Authentication: register Student, login, recover/reset password, logout.
- Admin: create staff accounts, activate/suspend accounts, list users.
- Teacher: create Draft exam, add/edit Draft questions, submit for approval.
- Coordinator: list pending exams, approve or reject with a review note.
- Student: list eligible Published exams, start/resume attempt, autosave answer, submit, view result.
- Practice: browse practice questions, create practice attempt, save practice answers, view practice history.

## Migration strategy

1. Freeze and document the C terminal CSV schema.
2. Create relational tables with primary keys, foreign keys, unique constraints, and indexes.
3. Write a one-time import utility that validates each CSV row before insertion.
4. Compare imported record counts and representative records against the source CSV files.
5. Build authenticated APIs around the existing domain workflow.
6. Build the browser UI against those APIs; do not duplicate authorization or scoring rules in frontend code.
7. Keep the C terminal prototype as the assessment/demo milestone and as a reference implementation, not as the production web backend.
