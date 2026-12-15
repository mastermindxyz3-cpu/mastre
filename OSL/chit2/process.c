#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void print_values(const char *role, const int values[], int count)
{
    printf("%s:", role);
    for (int i = 0; i < count; ++i) printf(" %d", values[i]);
    putchar('\n');
}

static void insertion_sort(int values[], int count)
{
    for (int i = 1; i < count; ++i) {
        int key = values[i], j = i;
        while (j > 0 && values[j - 1] > key) {
            values[j] = values[j - 1];
            --j;
        }
        values[j] = key;
    }
}

static void selection_sort(int values[], int count)
{
    for (int i = 0; i < count - 1; ++i) {
        int smallest = i;
        for (int j = i + 1; j < count; ++j)
            if (values[j] < values[smallest]) smallest = j;
        int temp = values[i];
        values[i] = values[smallest];
        values[smallest] = temp;
    }
}

static int sort_demo(void)
{
    int count, values[64];
    puts("How many integers?");
    if (scanf("%d", &count) != 1 || count < 1 || count > 64) return 1;
    printf("Enter %d integers:\n", count);
    for (int i = 0; i < count; ++i)
        if (scanf("%d", &values[i]) != 1) return 1;

    pid_t child = fork();  /* The parent and child get separate copies. */
    if (child < 0) { perror("fork"); return 1; }
    if (child == 0) {
        insertion_sort(values, count);
        print_values("Child  (insertion sort)", values, count);
        char *const args[] = {"echo", "Child: execve replaced the process image.", NULL};
        char *const env[] = {NULL};
        execve("/bin/echo", args, env);
        perror("execve");
        _exit(127);
    }
    selection_sort(values, count);
    int status;
    pid_t reaped;
    do { reaped = wait(&status); } while (reaped < 0 && errno == EINTR);
    if (reaped < 0) { perror("wait"); return 1; }
    print_values("Parent (selection sort)", values, count);
    printf("Parent: wait reaped child PID %ld.\n", (long)reaped);
    return !(WIFEXITED(status) && WEXITSTATUS(status) == 0);
}

static int state_demo(int zombie)
{
    int gate[2];
    if (pipe(gate) < 0) { perror("pipe"); return 1; }
    pid_t parent = getpid(), child = fork();
    if (child < 0) { perror("fork"); return 1; }
    if (child == 0) {
        close(gate[1]);
        char unused;
        /* EOF means the parent published both PIDs before proceeding. */
        if (read(gate[0], &unused, 1) != 0) _exit(1);
        close(gate[0]);
        if (zombie) _exit(0);
        sleep(14);  /* Stay alive after the original parent exits. */
        _exit(0);
    }
    close(gate[0]);
    printf("%ld %ld\n", (long)parent, (long)child);
    close(gate[1]);
    if (!zombie) return 0;
    sleep(15);  /* Leave an exited child visible as Z before reaping. */
    return wait(NULL) < 0;
}

int main(int argc, char *argv[])
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc == 1) return sort_demo();
    if (argc == 2 && strcmp(argv[1], "zombie") == 0) return state_demo(1);
    if (argc == 2 && strcmp(argv[1], "orphan") == 0) return state_demo(0);
    fprintf(stderr, "Usage: %s [zombie|orphan]\n", argv[0]);
    return 1;
}
