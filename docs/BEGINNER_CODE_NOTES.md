# Beginner-friendly code notes

## Changes in this version
- Removed the password Show/Hide question. Passwords are always hidden while typing.
- Removed the small `line()` wrapper; the program now calls `read_line()` directly.
- Removed the small `yes()` helper; submit confirmation uses a simple `if` condition.
- Removed the unused parameter from `next_id()`.
- Removed unused result-calculation variables and combined score calculation into one loop.
- Expanded the Admin setup, Login, and password input code into clearer steps.
- Added Part comments to help the team find each section.

## Important security rule
The CSV file stores a password hash and a random salt, not the original password.
The password hashing code is kept because it is required for the teacher's CSV/password-security requirement.
