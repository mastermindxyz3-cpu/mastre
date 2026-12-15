#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COUNT 5
#define ROUNDS 3
static sem_t turns[COUNT], forks[COUNT];
static int meals[COUNT];

static void take(sem_t *sem)
{
    while (sem_wait(sem) == -1) {
        if (errno != EINTR) { perror("sem_wait"); exit(EXIT_FAILURE); }
    }
}

static void *dine(void *argument)
{
    int id = *(int *)argument;
    int left = id, right = (id + 1) % COUNT;
    for (int round = 1; round <= ROUNDS; ++round) {
        /* Pass a baton in cyclic order: no philosopher can be bypassed. */
        take(&turns[id]);
        take(&forks[left]);
        take(&forks[right]);
        printf("Round %d: P%d ate with forks %d and %d\n", round, id, left, right);
        ++meals[id];
        sem_post(&forks[right]);
        sem_post(&forks[left]);
        /* Release both forks before granting the next turn: no circular wait. */
        sem_post(&turns[right]);
    }
    return NULL;
}

int main(void)
{
    pthread_t threads[COUNT];
    int ids[COUNT];
    for (int i = 0; i < COUNT; ++i) {
        if (sem_init(&forks[i], 0, 1) || sem_init(&turns[i], 0, i == 0)) {
            perror("sem_init");
            return EXIT_FAILURE;
        }
    }
    for (int i = 0; i < COUNT; ++i) {
        ids[i] = i;
        int error = pthread_create(&threads[i], NULL, dine, &ids[i]);
        if (error) { fprintf(stderr, "pthread_create: %s\n", strerror(error)); return EXIT_FAILURE; }
    }
    for (int i = 0; i < COUNT; ++i) pthread_join(threads[i], NULL);
    printf("Meals eaten:");
    for (int i = 0; i < COUNT; ++i) {
        printf(" P%d=%d", i, meals[i]);
        sem_destroy(&turns[i]);
        sem_destroy(&forks[i]);
    }
    puts("\nEvery thread completed all rounds.");
    return EXIT_SUCCESS;
}
