# Usability Update — v7

This update keeps the existing role names, dashboard options, and account workflow while improving terminal navigation and readability.

## Navigation

- During Student Login, Teacher Login, and Admin Login, enter `0` at the email or password prompt to return to the Main Menu.
- During Student Registration, enter `0` at any name, email, password, confirmation, security-question, or security-answer prompt to return to the Main Menu.
- During Forgot Student Password, enter `0` at any prompt to return to the Main Menu.
- During Admin > Create Teacher Account, enter `0` at any prompt to return to the Main Menu.
- During Admin > Activate/Suspend Account, enter `0` at an input prompt to return to the Main Menu.
- Dashboard option `0` continues to mean Logout.
- First-time Admin setup remains a guided mandatory setup when no Admin exists.

## Terminal readability

- Section headings and menu options are centered using the detected terminal width.
- The layout falls back to 80 columns if terminal width cannot be detected.
- Existing menu labels and option numbers are preserved.

## Build and run

```bash
make clean
make
./online_exam
```

## Scope note

This release adds Main Menu navigation to the account-related workflows above. Exam creation, question entry, and exam-taking prompts can receive the same cancel/back convention in a later pass, with care taken not to conflict with valid exam IDs or answer choices.
