#include <stdio.h>

#define PROCESSES 5
#define TYPES 3

static int read_vector(int vector[TYPES])
{
    for (int r = 0; r < TYPES; ++r)
        if (scanf("%d", &vector[r]) != 1 || vector[r] < 0 || vector[r] > 1000000)
            return 0;
    return 1;
}

int main(void)
{
    int allocated[PROCESSES][TYPES], maximum[PROCESSES][TYPES];
    int need[PROCESSES][TYPES], work[TYPES];
    int finished[PROCESSES] = {0}, sequence[PROCESSES], count = 0;
    for (int p = 0; p < PROCESSES; ++p) {
        printf("Allocation for P%d (3 values): ", p);
        if (!read_vector(allocated[p])) return 1;
    }
    for (int p = 0; p < PROCESSES; ++p) {
        printf("Maximum for P%d (3 values): ", p);
        if (!read_vector(maximum[p])) return 1;
    }
    printf("Available (3 values): ");
    if (!read_vector(work)) return 1;

    puts("      Allocation    Maximum      Need");
    for (int p = 0; p < PROCESSES; ++p) {
        for (int r = 0; r < TYPES; ++r) {
            need[p][r] = maximum[p][r] - allocated[p][r];
            if (need[p][r] < 0) { fputs("Allocation exceeds maximum\n", stderr); return 1; }
        }
        printf("P%d    %d %d %d         %d %d %d        %d %d %d\n", p,
               allocated[p][0], allocated[p][1], allocated[p][2],
               maximum[p][0], maximum[p][1], maximum[p][2],
               need[p][0], need[p][1], need[p][2]);
    }
    printf("Initial available: [%d %d %d]\n", work[0], work[1], work[2]);
    while (count < PROCESSES) {
        int before = count;
        for (int p = 0; p < PROCESSES; ++p) {
            if (finished[p]) continue;
            int r = 0;
            while (r < TYPES && need[p][r] <= work[r]) ++r;
            if (r != TYPES) continue;
            /* Simulate completion and return P's held resources to Work. */
            for (r = 0; r < TYPES; ++r) work[r] += allocated[p][r];
            printf("P%d can finish; work becomes [%d %d %d]\n", p, work[0], work[1], work[2]);
            finished[p] = 1;
            sequence[count++] = p;
        }
        if (count == before) { puts("Unsafe state: no safe sequence."); return 0; }
    }
    printf("Safe sequence: P%d", sequence[0]);
    for (int i = 1; i < count; ++i) printf(" -> P%d", sequence[i]);
    putchar('\n');
    return 0;
}
