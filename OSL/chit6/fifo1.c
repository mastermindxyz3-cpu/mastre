#include <stdio.h>
#include <string.h>

int main(void)
{
    puts("Enter sentences, then type END on its own line:");
    FILE *request = fopen("request.fifo", "w");
    if (!request) { perror("request.fifo"); return 1; }
    char line[256];
    while (fgets(line, sizeof line, stdin) && strcmp(line, "END\n") != 0)
        if (fputs(line, request) == EOF) { perror("write request"); return 1; }
    /* Closing the first FIFO tells Terminal 2 it has all the text. */
    if (fclose(request) == EOF) { perror("close request"); return 1; }
    FILE *reply = fopen("reply.fifo", "r");
    if (!reply) { perror("reply.fifo"); return 1; }
    puts("Reply from Terminal 2:");
    while (fgets(line, sizeof line, reply)) fputs(line, stdout);
    int error = ferror(reply);
    fclose(reply);
    return error != 0;
}
