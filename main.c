/* StudyTrack CLI — a compact, file-backed study planner in portable C11. */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TASKS 200
#define COURSE_LEN 48
#define TITLE_LEN 120
#define LINE_LEN 512

typedef struct {
    int id;
    int done;
    char course[COURSE_LEN];
    char title[TITLE_LEN];
} Task;

static Task tasks[MAX_TASKS];
static size_t count;
static const char *data_path = "tasks.tsv";

typedef enum { END_INPUT, OK_INPUT, BAD_INPUT } InputResult;

/* Read one full line. Discard any overflow to keep subsequent prompts aligned. */
static InputResult read_line(char *buffer, size_t capacity, FILE *stream) {
    if (!fgets(buffer, (int)capacity, stream)) return END_INPUT;
    size_t n = strlen(buffer);
    if (n && buffer[n - 1] == '\n') buffer[--n] = '\0';
    else if (!feof(stream)) {
        int ch;
        while ((ch = fgetc(stream)) != '\n' && ch != EOF) {}
        return BAD_INPUT;
    }
    if (n && buffer[n - 1] == '\r') buffer[n - 1] = '\0';
    return OK_INPUT;
}

static int parse_int(const char *s, int *value) {
    char *end;
    errno = 0;
    long n = strtol(s, &end, 10);
    if (errno || end == s || *end || n < 0 || n > INT_MAX) return 0;
    *value = (int)n;
    return 1;
}

static InputResult prompt(const char *label, char *buffer, size_t capacity) {
    fputs(label, stdout);
    fflush(stdout);
    InputResult result = read_line(buffer, capacity, stdin);
    if (result == BAD_INPUT) puts("Input is too long. Please try again.");
    return result;
}

/* TSV fields cannot contain tabs or control characters; preserve spaces. */
static int valid_field(const char *s) {
    int nonspace = 0;
    if (!*s) return 0;
    for (; *s; ++s) {
        unsigned char ch = (unsigned char)*s;
        if (ch < 32 || ch == 127) return 0;
        if (ch != ' ') nonspace = 1;
    }
    return nonspace;
}

static int find_task(int id) {
    for (size_t i = 0; i < count; ++i) if (tasks[i].id == id) return (int)i;
    return -1;
}

static int load_tasks(void) {
    FILE *file = fopen(data_path, "r");
    if (!file) {
        if (errno == ENOENT) return 1;
        perror(data_path);
        return 0;
    }
    char line[LINE_LEN];
    InputResult status;
    unsigned long line_number = 0;
    while ((status = read_line(line, sizeof line, file)) != END_INPUT) {
        ++line_number;
        if (status != OK_INPUT || count >= MAX_TASKS) goto malformed;
        char *id = line;
        char *done = strchr(id, '\t');
        if (!done) goto malformed;
        *done++ = '\0';
        char *course = strchr(done, '\t');
        if (!course) goto malformed;
        *course++ = '\0';
        char *title = strchr(course, '\t');
        if (!title) goto malformed;
        *title++ = '\0';
        Task task;
        if (!parse_int(id, &task.id) || task.id == 0 || find_task(task.id) >= 0 ||
            !parse_int(done, &task.done) || task.done > 1 ||
            !valid_field(course) || !valid_field(title) ||
            strlen(course) >= sizeof task.course || strlen(title) >= sizeof task.title)
            goto malformed;
        strcpy(task.course, course);
        strcpy(task.title, title);
        tasks[count++] = task;
    }
    if (ferror(file)) {
        perror("Reading tasks");
        fclose(file);
        return 0;
    }
    fclose(file);
    return 1;
malformed:
    fprintf(stderr, "Invalid task data at line %lu; original file left unchanged.\n", line_number);
    fclose(file);
    return 0;
}

/* Save to a temporary sibling first, then replace the old file. */
static int save_tasks(void) {
    char temp[LINE_LEN];
    int n = snprintf(temp, sizeof temp, "%s.tmp", data_path);
    if (n < 0 || (size_t)n >= sizeof temp) {
        fputs("Data file path is too long.\n", stderr);
        return 0;
    }
    FILE *file = fopen(temp, "w");
    if (!file) { perror("Saving tasks"); return 0; }
    int ok = 1;
    for (size_t i = 0; i < count; ++i) {
        Task *t = &tasks[i];
        if (fprintf(file, "%d\t%d\t%s\t%s\n", t->id, t->done, t->course, t->title) < 0)
            ok = 0;
    }
    if (fclose(file) != 0) ok = 0;
    if (!ok) {
        fputs("Could not write task data.\n", stderr);
        remove(temp);
        return 0;
    }
    if (rename(temp, data_path) != 0) {
        perror("Replacing task data");
        remove(temp);
        return 0;
    }
    return 1;
}

static void list_tasks(void) {
    if (!count) { puts("No tasks yet. Add your first study goal!"); return; }
    size_t completed = 0;
    puts("\n ID  Status  Course | Task\n-------------------------------------------");
    for (size_t i = 0; i < count; ++i) {
        Task *t = &tasks[i];
        printf("%3d  [%c]     %s | %s\n", t->id, t->done ? 'x' : ' ', t->course, t->title);
        completed += (size_t)t->done;
    }
    printf("\n%zu/%zu complete (%zu%%)\n", completed, count, completed * 100 / count);
}

static int get_task_index(void) {
    char line[32];
    int id;
    if (prompt("Task ID: ", line, sizeof line) != OK_INPUT) return -1;
    if (!parse_int(line, &id)) { puts("Enter a valid ID."); return -1; }
    int index = find_task(id);
    if (index < 0) puts("Task not found.");
    return index;
}

static void add_task(void) {
    if (count == MAX_TASKS) { puts("Task limit reached."); return; }
    Task t = {0};
    int largest = 0;
    for (size_t i = 0; i < count; ++i) if (tasks[i].id > largest) largest = tasks[i].id;
    if (largest == INT_MAX) { puts("Task ID limit reached."); return; }
    t.id = largest + 1;
    if (prompt("Course: ", t.course, sizeof t.course) != OK_INPUT ||
        prompt("Task: ", t.title, sizeof t.title) != OK_INPUT) return;
    if (!valid_field(t.course) || !valid_field(t.title)) {
        puts("Course and task must be non-empty, without tabs or control characters.");
        return;
    }
    tasks[count++] = t;
    if (save_tasks()) printf("Task %d added.\n", t.id);
    else { --count; puts("Task was not saved."); }
}

static void edit_task(void) {
    int index = get_task_index();
    if (index < 0) return;
    Task before = tasks[index], after = before;
    char course[COURSE_LEN], title[TITLE_LEN];
    if (prompt("New course (blank to keep): ", course, sizeof course) != OK_INPUT ||
        prompt("New task (blank to keep): ", title, sizeof title) != OK_INPUT) return;
    if ((*course && !valid_field(course)) || (*title && !valid_field(title))) {
        puts("Invalid field."); return;
    }
    if (*course) strcpy(after.course, course);
    if (*title) strcpy(after.title, title);
    tasks[index] = after;
    if (save_tasks()) puts("Task updated.");
    else { tasks[index] = before; puts("Update was not saved."); }
}

static void toggle_task(void) {
    int index = get_task_index();
    if (index < 0) return;
    tasks[index].done = !tasks[index].done;
    if (save_tasks()) puts(tasks[index].done ? "Task completed!" : "Task reopened.");
    else { tasks[index].done = !tasks[index].done; puts("Change was not saved."); }
}

static void delete_task(void) {
    int index = get_task_index();
    if (index < 0) return;
    char answer[8];
    if (prompt("Delete this task? [y/N]: ", answer, sizeof answer) != OK_INPUT ||
        (strcmp(answer, "y") && strcmp(answer, "Y"))) { puts("Deletion cancelled."); return; }
    Task removed = tasks[index];
    size_t i = (size_t)index;
    memmove(&tasks[i], &tasks[i + 1], (count - i - 1) * sizeof(Task));
    --count;
    if (save_tasks()) puts("Task deleted.");
    else {
        memmove(&tasks[i + 1], &tasks[i], (count - i) * sizeof(Task));
        tasks[i] = removed;
        ++count;
        puts("Deletion was not saved.");
    }
}

int main(int argc, char *argv[]) {
    if (argc > 2) {
        fprintf(stderr, "Usage: %s [data-file]\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (argc == 2) {
        if (!strcmp(argv[1], "--help")) {
            printf("Usage: %s [data-file]\nDefault: tasks.tsv in the current directory.\n", argv[0]);
            return EXIT_SUCCESS;
        }
        data_path = argv[1];
    }
    if (!load_tasks()) return EXIT_FAILURE;
    puts("StudyTrack CLI | Small steps, steady progress.");
    char line[16];
    int choice;
    for (;;) {
        puts("\n1. List tasks\n2. Add task\n3. Edit task\n4. Toggle complete\n5. Delete task\n0. Exit");
        InputResult status = prompt("Choose: ", line, sizeof line);
        if (status == END_INPUT) break;
        if (status == BAD_INPUT) continue;
        if (!parse_int(line, &choice)) { puts("Enter a menu number."); continue; }
        switch (choice) {
            case 0: puts("See you next study session!"); return EXIT_SUCCESS;
            case 1: list_tasks(); break;
            case 2: add_task(); break;
            case 3: edit_task(); break;
            case 4: toggle_task(); break;
            case 5: delete_task(); break;
            default: puts("Choose 0 through 5.");
        }
    }
    return EXIT_SUCCESS;
}
