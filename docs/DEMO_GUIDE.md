# Terminal Demonstration Guide

Use a fresh copy of the project for a clean presentation. Do not include real personal credentials in screenshots.

## Suggested live demonstration order

1. **First launch:** show the first-run Admin setup and create an Admin account.
2. **Admin role:** log in, create a Teacher account, and show the user list.
3. **Student registration:** return to the main menu and register a Student with a DIU email and strong password.
4. **Teacher role:** log in as Teacher, create a draft exam, and add at least two MCQ questions. Each question requires four options, a correct answer, marks, and suggested time.
5. **Publish:** submit the exam for Coordinator approval; then log in as Department Coordinator and approve it before it appears as Published.
6. **Student role:** log in as Student, view published exams, and start the exam.
7. **Exam controls:** demonstrate answer selection, next/previous navigation, review marking, and immediate answer saving.
8. **Recovery:** leave an attempt unfinished, close the application, reopen it, and select the same exam. The previously saved answers and original deadline should still be present.
9. **Submission:** submit the exam and show automatic MCQ marking.
10. **Results / practice:** show result history and try the Practice Hub. Explain that practice does not change official results.

## Likely viva questions

- **Where is role selection implemented?** In `src/main.c`, inside `main()`. The selected role is passed to `authenticate()` and compared with the role stored in the account record.
- **Where is registration implemented?** In `register_student()` in `src/user.c`.
- **How are teacher accounts created?** `admin_create_teacher()` is accessible only from the Admin dashboard.
- **Can a password be shown or hidden?** Before password entry, the program asks whether to show the typed characters. Enter `y` to show; press Enter or enter `n` to hide.
- **How are passwords stored?** `src/security.c` generates a random salt and derives a PBKDF2-HMAC-SHA256 hash. Plaintext passwords are never written to the CSV file. This is one-way password hashing, not reversible encryption.
- **Where are accounts stored?** `data/users.csv`, through functions in `src/storage.c`.
- **Where are exams and questions stored?** `data/exams.csv` and `data/questions.csv`.
- **How does autosave work?** After an answer is selected, the answer is written to `data/attempts.csv` through a temporary file and replacement operation.
- **How does recovery work?** The attempt stores its start time, absolute deadline, submission status, and saved answers. On reopening, the application loads the unfinished attempt and uses the same deadline.
- **How is the result calculated?** `save_result()` compares each selected option with the stored correct option and adds the question marks for correct answers.
- **Is this a real internet-based online exam server?** No. This milestone is a local C terminal prototype. Networked multi-device exams are part of the future Full-Stack phase.


## CSV privacy demonstration

On macOS, run `ls -ld data` and `ls -l data/*.csv`. The data directory should be owner-only (`700`) and CSV files owner read/write only (`600`). Open `data/users.csv` in a text editor and show that the password column contains a salt and a PBKDF2 hash, not the password typed during registration. A CSV file alone does not reveal the original password. These local permissions protect against other local accounts, not someone with access to the same account or administrator privileges.
