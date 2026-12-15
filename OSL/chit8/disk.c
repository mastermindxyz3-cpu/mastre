#include <stdio.h>
#include <stdlib.h>

#define MAX_REQUESTS 64

static void visit(int cylinder, int *head, long *movement)
{
    *movement += labs((long)cylinder - *head);
    *head = cylinder;
    printf(" -> %d", cylinder);
}

static int ascending(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static void sstf(const int queue[], int count, int head)
{
    int served[MAX_REQUESTS] = {0};
    long movement = 0;
    printf("SSTF:   %d", head);
    for (int step = 0; step < count; ++step) {
        int best = -1;
        for (int i = 0; i < count; ++i)
            if (!served[i] && (best == -1 ||
                labs((long)queue[i] - head) < labs((long)queue[best] - head))) best = i;
        served[best] = 1;
        visit(queue[best], &head, &movement);
    }
    printf("\nTotal movement: %ld\n", movement);
}

static void sweep(const int q[], int n, int head, int last, char direction, int scan)
{
    long movement = 0;
    int split = 0;
    while (split < n && (q[split] < head || (direction == 'l' && q[split] == head))) ++split;
    printf("%s: %d", scan ? "SCAN  " : "C-LOOK", head);
    /* SCAN goes to the boundary before reversing; C-LOOK wraps to a request. */
    if (direction == 'h') {
        for (int i = split; i < n; ++i) visit(q[i], &head, &movement);
        if (scan && split > 0 && head != last) { visit(last, &head, &movement); printf(" (end)"); }
        for (int k = 0; k < split; ++k)
            visit(q[scan ? split - 1 - k : k], &head, &movement);
    } else {
        for (int i = split - 1; i >= 0; --i) visit(q[i], &head, &movement);
        if (scan && split < n && head != 0) { visit(0, &head, &movement); printf(" (end)"); }
        for (int k = 0; k < n - split; ++k)
            visit(q[scan ? split + k : n - 1 - k], &head, &movement);
    }
    printf("\nTotal movement: %ld\n", movement);
}

int main(void)
{
    int count, queue[MAX_REQUESTS], head, cylinders;
    char direction;
    puts("Number of requests:");
    if (scanf("%d", &count) != 1 || count < 1 || count > MAX_REQUESTS) return 1;
    printf("Enter %d cylinder requests:\n", count);
    for (int i = 0; i < count; ++i) if (scanf("%d", &queue[i]) != 1) return 1;
    puts("Initial head position:");
    if (scanf("%d", &head) != 1) return 1;
    puts("Number of cylinders:");
    if (scanf("%d", &cylinders) != 1 || head < 0 || head >= cylinders) return 1;
    for (int i = 0; i < count; ++i) if (queue[i] < 0 || queue[i] >= cylinders) return 1;
    puts("Direction (h = higher, l = lower):");
    if (scanf(" %c", &direction) != 1 || (direction != 'h' && direction != 'l')) return 1;
    puts("Routes (start at head; end marks the SCAN boundary):");
    sstf(queue, count, head);
    qsort(queue, count, sizeof queue[0], ascending);
    sweep(queue, count, head, cylinders - 1, direction, 1);
    sweep(queue, count, head, cylinders - 1, direction, 0);
    return 0;
}
