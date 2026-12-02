# Test Checklist and Verification Record

## Automated integration coverage

Run from the project root:

```sh
make test
```

The C integration test harness compiles the application and uses an isolated temporary data directory. It verifies:

- [x] First-run Admin setup.
- [x] Admin creates Teacher and Department Coordinator accounts.
- [x] Student registration with a valid DIU email.
- [x] Teacher creates a Draft exam and adds an MCQ.
- [x] Teacher submits an exam for Department Coordinator approval.
- [x] Pending exams are hidden from Students.
- [x] Teacher cannot modify questions after an exam leaves Draft status.
- [x] Department Coordinator approves a pending exam.
- [x] Student answers are autosaved to `attempts.csv`.
- [x] An unfinished attempt resumes with its saved answer after restarting the application.
- [x] Official exam submission and automatic MCQ score calculation.
- [x] An already-expired in-progress attempt is automatically submitted and receives an official result.
- [x] Result history displays the submitted score.
- [x] Practice Hub scoring does not change official attempts or results.
- [x] A submitted official exam cannot be attempted again by the same Student.
- [x] Plaintext passwords are not stored in `users.csv`.
- [x] All five CSV files retain their documented column counts.

## Additional manual checks still required on the target Mac

- [ ] Wrong-role login is rejected.
- [ ] Three incorrect password attempts end the current login flow.
- [ ] Admin can suspend and reactivate a non-Admin account.
- [ ] A suspended account cannot log in.
- [ ] Student password recovery works with the correct security answer.
- [ ] The old password stops working after a successful password reset.
- [ ] Duplicate registration is prevented.
- [ ] Password characters are hidden in the interactive Terminal.

## Build and runtime checks

- [x] Clean Clang build with `-std=c11 -Wall -Wextra -Wpedantic -O2`.
- [x] Build with `-Werror`.
- [x] Full workflow run under UndefinedBehaviorSanitizer; no diagnostics were reported.
- [ ] AddressSanitizer could not run in the current execution environment because its shadow-memory reservation failed; repeat on the target Mac if available.
- [ ] Repeat the complete demonstration workflow on the target Mac before the classroom presentation.

## Password and CSV checks on the target Mac

- [ ] During registration, confirm password characters are hidden in the interactive terminal.
- [ ] Open `data/users.csv` and confirm plaintext passwords are absent.
- [ ] Confirm application data files use `.csv` extensions.
- [ ] On macOS, check permissions with `ls -ld data` and `ls -l data/*.csv`; expect owner-only directory and file permissions.

## Important test scope

The automated integration script covers the primary happy path and important regression cases. It does not simulate multiple concurrent processes, power loss during CSV writes, a full 300-minute timed exam, or every malformed-input combination. This remains a local coursework prototype rather than a production multi-user examination service.
