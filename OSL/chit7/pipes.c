#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int copy_stream(FILE *input, FILE *output)
{
    char buffer[4096];
    size_t bytes;
    while ((bytes = fread(buffer, 1, sizeof buffer, input)) != 0)
        if (fwrite(buffer, 1, bytes, output) != bytes) return 1;
    return !!ferror(input);
}

static int send_file(int request_fd, int reply_fd)
{
    FILE *request = fdopen(request_fd, "r"), *reply = fdopen(reply_fd, "w");
    if (!request || !reply) { perror("fdopen"); return 1; }
    char path[4096];
    if (!fgets(path, sizeof path, request)) return 1;
    fclose(request);
    path[strcspn(path, "\n")] = '\0';
    FILE *file = fopen(path, "rb");
    if (!file) { perror(path); return 1; }
    int error = copy_stream(file, reply);
    fclose(file);
    return fclose(reply) == EOF || error;
}

int main(void)
{
    char path[4096];
    printf("Enter the file path: ");
    fflush(stdout);
    if (!fgets(path, sizeof path, stdin) || !strchr(path, '\n')) return 1;
    int request[2], reply[2];
    if (pipe(request) < 0 || pipe(reply) < 0) { perror("pipe"); return 1; }
    pid_t child = fork();
    if (child < 0) { perror("fork"); return 1; }
    if (child == 0) {
        close(request[1]);
        close(reply[0]);
        _exit(send_file(request[0], reply[1]));
    }
    /* Close unused ends so both readers can see EOF. */
    close(request[0]);
    close(reply[1]);
    FILE *to_child = fdopen(request[1], "w"), *from_child = fdopen(reply[0], "r");
    if (!to_child || !from_child) { perror("fdopen"); return 1; }
    int error = fputs(path, to_child) == EOF;
    if (fclose(to_child) == EOF) error = 1;
    puts("File contents received from the child:");
    if (copy_stream(from_child, stdout)) error = 1;
    fclose(from_child);
    int status;
    return waitpid(child, &status, 0) < 0 || !WIFEXITED(status) || WEXITSTATUS(status) || error;
}
