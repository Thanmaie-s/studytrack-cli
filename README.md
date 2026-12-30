# StudyTrack CLI 📚

**A small command-line study planner built with C11.** Add coursework tasks, edit them, mark them complete, and keep your goals between study sessions. No account, API, or internet connection needed.

This is an original **AI-assisted learning starter** for Thanmaie S to study, test, and extend while learning C and Git. It is not presented as independently authored coursework.

## Features

- Add, list, edit, complete/reopen, and delete up to 200 tasks
- Track your completed-task percentage
- Store your tasks locally in a tab-separated file
- Validate inputs; cancel deletion unless explicitly confirmed
- Save updates via a temporary file and protect malformed data

## Run locally

You need a C11 compiler (GCC or Clang) and Make. Tested on Linux; on macOS with Xcode command-line tools installed, the same commands should work.

```sh
make
./studytrack
```

Or compile directly:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -o studytrack main.c
./studytrack
```

By default, personal tasks are kept in `tasks.tsv` (excluded by Git). For a separate list:

```sh
./studytrack revision.tsv
```

On Windows, use a WSL Linux terminal or a Linux-compatible environment. The temporary-file replacement logic is designed for POSIX systems. Run only one instance against the same data file at a time.

## Example

```text
StudyTrack CLI | Small steps, steady progress.

1. List tasks
2. Add task
3. Edit task
4. Toggle complete
5. Delete task
0. Exit
Choose: 2
Course: C Programming
Task: Practice arrays
Task 1 added.

Choose: 4
Task ID: 1
Task completed!

Choose: 1
 ID  Status  Course | Task
-------------------------------------------
  1  [x]     C Programming | Practice arrays

1/1 complete (100%)
```

## How it works

| Part | What you'll learn |
| --- | --- |
| `Task` struct | Modeling data with fields |
| `read_line` / `parse_int` | Safe input and validation |
| `add_task` / `edit_task` / `toggle_task` / `delete_task` | CRUD operations and arrays |
| `load_tasks` / `save_tasks` | File I/O and persistence |
| `test.sh` | Testing through the real executable |

Run the tests:

```sh
make test
```

## Your first Git practice

1. Make a local copy (clone the repo once its GitHub URL is available).
2. Create a branch: `git switch -c feature/pending-count`.
3. Modify `list_tasks()` to display the number of unfinished tasks.
4. Run `make test`, and add a test that checks the new line.
5. Review your own changes: `git diff`.
6. Stage and commit: `git add main.c test.sh` and `git commit -m "Show pending study tasks"`.
7. Push the branch, then open a pull request on GitHub for review. Explain what changed and how you tested it.

## Ideas for future versions

- Filter tasks by course
- Add due dates and a priority field
- Sort by deadline
- Export a weekend revision checklist

## Data and privacy

The app runs locally. Do not commit files containing your real coursework or personal details. The default data file is ignored; add any custom storage file to `.git/info/exclude` or `.gitignore` before committing. This simple learning project is not intended for sensitive or concurrent data storage.
