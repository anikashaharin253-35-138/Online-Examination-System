# Authentication and Registration Guide

This guide is for the Login and Registration assessment.

## Where to find the code in VS Code

Open the **Online_Examination_System** folder (not only the `src` folder).

| File | What it contains |
|---|---|
| `src/main.c` | Main menu, role selection, terminal UI, and application routing |
| `src/user.c` | Initial Admin setup, Student registration, shared login, and password recovery |
| `src/admin.c` | Teacher and Department Coordinator account creation and account management |
| `src/validation.c` | Reading input, hidden password input, DIU email validation, and password rules |
| `src/security.c` | Password hashing and password verification |
| `src/storage.c` | Saving, finding, and updating user accounts in `data/users.csv` |
| `include/storage.h` | `User` structure and user-storage function declarations |

## Important functions

All line numbers can change if the code is edited. Use VS Code Search (`Cmd + F`) and search for the function name.

| Function | File | Purpose |
|---|---|---|
| `main()` | `src/main.c` | Shows the role menu and sends the user to the correct login/dashboard |
| `setup_admin()` | `src/user.c` | Creates the first Admin account if no Admin exists |
| `register_student()` | `src/user.c` | Registers a Student directly |
| `admin_create_teacher()` | `src/admin.c` | Allows Admin to create a Teacher account |
| `authenticate()` | `src/user.c` | Common login function for all four roles |
| `is_valid_diu_email()` | `src/validation.c` | Checks the `@diu.edu.bd` email format |
| `password_strength_errors()` | `src/validation.c` | Checks password length and character types |
| `make_password_hash()` | `src/security.c` | Creates a salted PBKDF2-HMAC-SHA256 password hash |
| `verify_password_hash()` | `src/security.c` | Checks a typed password against the saved hash |
| `append_user()` | `src/storage.c` | Saves a new user record to `data/users.csv` |
| `find_user_by_email()` | `src/storage.c` | Finds an account using its email |

## How the four roles are registered

### Student

1. Select **Student Registration** from the main menu.
2. Enter full name and a unique DIU email address.
3. Enter a password and confirm it.
4. Select a security question and enter its answer.
5. The program hashes the password and security answer, assigns the `STUDENT` role, and saves the account.

### Teacher

1. Login as Admin.
2. Select **Create Teacher Account** in the Admin dashboard.
3. Enter the Teacher name, unique DIU email, and password.
4. The program assigns the `TEACHER` role and saves the account.

Teacher self-registration is intentionally not available in this version. Admin creates Teacher accounts.

### Admin

1. On the first run, the program checks whether an Admin account exists.
2. If no Admin exists, it runs the first-time Admin setup.
3. The Admin enters name, unique DIU email, and password.
4. The program assigns the `ADMIN` role and saves the account.

## How login works

1. The user chooses Student, Teacher, Admin, or Department Coordinator on the main menu.
2. `main()` passes the selected role to `authenticate()`.
3. `authenticate()` reads the email and validates its DIU format.
4. `find_user_by_email()` searches the saved user records.
5. The function checks that the saved role matches the selected role.
6. It checks whether the account is active.
7. `verify_password_hash()` verifies the password.
8. A successful login returns the logged-in `User` to `main()`, which opens the matching dashboard.

The same `authenticate()` function is reused for all four roles. The selected role is passed as an argument, so the login logic is not duplicated.

## Why is the password not saved as plain text?

The program creates a random salt and derives a PBKDF2-HMAC-SHA256 hash. It stores the salt and hash, not the original password. During login, it derives a hash from the entered password and saved salt, then compares the result.

## Common viva questions

**Q1. What is the role of `main()`?**  
It is the program entry point. It checks the first-time Admin setup, displays the main menu, accepts the selected role, and opens the correct dashboard after successful login.

**Q2. Why do Student and Teacher registration differ?**  
Students can register themselves. Teacher accounts are created by Admin to prevent unrestricted Teacher registration.

**Q3. Why is one `authenticate()` function used for four roles?**  
The login steps are the same. Passing the selected role lets one function check the correct role without repeating the same code four times.

**Q4. What happens if a Student selects Teacher Login?**  
The email may exist, but the saved role does not match `TEACHER`, so login is rejected.

**Q5. What is `User`?**  
It is a structure that groups a user's name, email, password salt and hash, security question data, role, and account status.

**Q6. What is the purpose of `users.csv`?**  
It is the local data file where registered user records are stored so they remain available after the program closes.

**Q7. What is password hashing?**  
It converts a password into a derived value. This project stores the derived hash and salt instead of storing the original password.

**Q8. What does `find_user_by_email()` do?**  
It searches `data/users.csv` and returns the matching user record when the email exists.

**Q9. Why is the account role checked during login?**  
To make sure a Student cannot enter the Teacher or Admin dashboard by selecting a different role.

**Q10. What does the three-attempt limit do?**  
It stops the current login session after three incorrect password attempts.

## Build and run on macOS

From the project root folder in the VS Code terminal:

```bash
make clean
make
./online_exam
```

Do not delete the `data` folder when you want to keep the existing test accounts.


## Password visibility and CSV storage

Password characters are always hidden while typing during registration, confirmation, login, and password recovery.

User records are saved as CSV rows in `data/users.csv`. The password itself is never written to the file. The file stores a random salt and PBKDF2-HMAC-SHA256 password hash. A hash is one-way: the original password cannot be recovered from the saved hash. macOS/Linux file permissions are restricted to the current user (data directory 700; CSV files 600).

The other application data files are `exams.csv`, `questions.csv`, `attempts.csv`, and `results.csv`.
