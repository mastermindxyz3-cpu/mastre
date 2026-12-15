#include <ctype.h>
#include <stdio.h>

int main(void)
{
    puts("Waiting for Terminal 1...");
    FILE *request = fopen("request.fifo", "r");
    if (!request) { perror("request.fifo"); return 1; }
    long characters = 0, words = 0, lines = 0;
    int ch, inside_word = 0, last = EOF;
    while ((ch = fgetc(request)) != EOF) {
        ++characters;  /* Count bytes, including spaces and newlines. */
        if (ch == '\n') ++lines;
        if (isspace(ch)) inside_word = 0;
        else if (!inside_word) { ++words; inside_word = 1; }
        last = ch;
    }
    if (ferror(request)) { perror("read request"); return 1; }
    fclose(request);
    if (last != EOF && last != '\n') ++lines;

    FILE *report = fopen("counts.txt", "w");
    if (!report) { perror("counts.txt"); return 1; }
    fprintf(report, "Characters: %ld\nWords: %ld\nLines: %ld\n", characters, words, lines);
    if (fclose(report) == EOF) { perror("save counts.txt"); return 1; }

    /* Send the saved report back over the second FIFO. */
    report = fopen("counts.txt", "r");
    if (!report) { perror("counts.txt"); return 1; }
    FILE *reply = fopen("reply.fifo", "w");
    if (!reply) { perror("reply.fifo"); return 1; }
    while ((ch = fgetc(report)) != EOF)
        if (fputc(ch, reply) == EOF) { perror("write reply"); return 1; }
    int error = ferror(report);
    fclose(report);
    if (fclose(reply) == EOF || error) return 1;
    puts("Saved counts.txt and sent it to Terminal 1.");
    return 0;
}
