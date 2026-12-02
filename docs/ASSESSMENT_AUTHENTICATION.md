# Login, Registration and CSV Storage – Assessment Notes

## 1. Student registration
1. The student enters name and DIU email.
2. `is_valid_diu_email()` checks the email format.
3. `find_user_by_email()` checks whether the email already exists.
4. `read_secret()` reads the password without displaying it.
5. `password_strength_errors()` checks password strength.
6. `make_password_hash()` creates a random salt and PBKDF2-HMAC-SHA256 hash.
7. `append_user()` stores the account in `data/users.csv`.

## 2. Login
1. The user selects Student, Teacher, Admin or Department Coordinator.
2. `authenticate()` reads the email and checks its format.
3. `find_user_by_email()` loads the matching account from CSV.
4. The selected role is compared with the saved role.
5. Suspended accounts are rejected.
6. `verify_password_hash()` checks the entered password against the saved hash.
7. There are at most three password attempts.

## 3. Password storage
The CSV file does not store the original password. It stores a random salt and a PBKDF2-HMAC-SHA256 password hash. This is password hashing, not reversible encryption. A different random salt is generated for each password.

## 4. CSV fields
`users.csv` stores: name, email, password salt, password hash, security question, security-answer salt, security-answer hash, role and account status.

## 5. File permissions
On macOS/Linux, the application creates the `data` directory with permission 700 and the user CSV file with permission 600. This limits access for other local user accounts. It does not protect the file from someone who can access the same OS account or has administrator/root access.

## 6. Important functions for the assessment
- `register_student()` in `src/user.c` – creates a Student account.
- `admin_create_teacher()` – Admin creates a Teacher account.
- `setup_admin()` – creates the first Admin account.
- `authenticate()` in `src/user.c` – common login function for all four roles.
- `read_secret()` – hidden password input.
- `make_password_hash()` – creates the password hash.
- `verify_password_hash()` – verifies a password.
- `append_user()` – writes a user record to CSV.
- `find_user_by_email()` – searches for a user in CSV.

## 7. Tested workflow
- First Admin setup
- Student registration
- Student login
- Password hidden during terminal input
- Password hash and salt saved in CSV (not the original password)
- macOS/Linux data-folder and CSV permissions
- Compilation with the project's Makefile
