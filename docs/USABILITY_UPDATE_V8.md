# Usability Update — Version 8

## Scope
This update improves the existing C terminal interface without changing the main menu choices, role names, or existing account storage format.

## Changes
- Added ANSI status labels: SUCCESS, ERROR, NOTICE, INFO, and SECURITY.
- Added role-specific login greetings and dashboard heading colours:
  - Student: cyan, friendly and encouraging wording.
  - Teacher: blue, respectful wording.
  - Admin: magenta, administrative wording.
- Added a review/confirmation screen before a Student registration is saved.
- Added a review/confirmation screen before an Admin-created Teacher account is saved.
- Added a confirmation screen before a Student password reset is committed.
- Improved wording for invalid email, wrong role, suspended account, wrong password, duplicate registration, and successful registration/login.
- Confirmation screens accept `1` to confirm and `0` to cancel and return to the Main Menu.
- Preserved password hashing, salts, hidden password entry, role checks, duplicate email checks, and the three-attempt login limit.
- Fixed Admin Dashboard invalid-choice handling so valid choices are not followed by an erroneous warning.

## Registration flow change
Student registration now displays the name and email for review after the security answer. The password and security answer are never displayed. The account is saved only after the user chooses `1`.

## Teacher creation flow change
Admin-created Teacher details are shown for review before saving. The password is never displayed. The account is saved only after the user chooses `1`.

## Password recovery flow change
After the security answer and new password confirmation, the user must confirm the password change. Choosing `0` leaves the existing password unchanged.

## Build
Run from the project root:

```bash
make clean
make
./online_exam
```

## Suggested focused tests
1. Student login: verify cyan greeting and student-friendly message.
2. Teacher login: verify blue greeting and respectful message.
3. Admin login: verify magenta greeting and admin-specific message.
4. Student registration: check details, choose `1`, and verify account creation.
5. Student registration cancellation: choose `0` on the review screen and verify no account is created.
6. Teacher creation: confirm with `1`; separately cancel with `0` and verify no account is created.
7. Password recovery: confirm with `1`; separately cancel with `0` and verify the old password remains valid.
8. Verify duplicate email, invalid role, wrong password, and three-attempt protection still behave as before.

## Notes
ANSI colours are intended for modern terminals such as VS Code Terminal. Colour support can vary in older terminal emulators. This update does not add persistent login history or change the CSV schema.
