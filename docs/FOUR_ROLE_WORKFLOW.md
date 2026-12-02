# Four-role workflow update

## Role responsibilities

| Role | Responsibilities |
|---|---|
| Student | Registration, login, published exam participation, practice hub, results |
| Teacher | Exam creation, MCQ authoring, exam submission for publication review |
| Admin | User account creation and status management, system-level administration |
| Department Coordinator | Review pending exams and approve publication |

## Publication states

The `active` value in `exams.csv` represents the publication workflow:

- `0`: Draft (Teacher is still preparing the exam)
- `2`: Pending Approval (Teacher submitted the exam)
- `1`: Published (Department Coordinator approved it)

## Future full-stack alignment

Keep these same roles and responsibilities in the web application. The full-stack version may add descriptive questions, image/PDF answer uploads, manual written-answer marking by Teachers, automatic MCQ marking, and richer reporting. These are extensions of the same examination workflow, not replacements for the terminal edition's role model.


## Source module separation

- `user.c`: common login, authentication, first Admin setup, Student registration, and password recovery.
- `student.c`: Student dashboard and result view.
- `teacher.c`: exam creation, MCQ authoring, and approval submission.
- `admin.c`: account creation, user listing, activation, and suspension.
- `coordinator.c`: pending exam review and publication approval.
- `main.c`: shared terminal UI, CSV exam/question operations, attempt engine, and application routing.
