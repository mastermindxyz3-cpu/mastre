#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAPACITY 3
#define ITEMS 8
static int buffer[CAPACITY], head, tail, used;
static sem_t empty_slots, full_slots;
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

static void take(sem_t *sem)
{
    while (sem_wait(sem) == -1) {
        if (errno != EINTR) { perror("sem_wait"); exit(EXIT_FAILURE); }
    }
}

static void *produce(void *unused)
{
    (void)unused;
    for (int item = 1; item <= ITEMS; ++item) {
        take(&empty_slots);  /* Wait before locking, so the consumer can run. */
        pthread_mutex_lock(&mutex);
        buffer[tail] = item;
        tail = (tail + 1) % CAPACITY;
        printf("Produced %d   slots used: %d/%d\n", item, ++used, CAPACITY);
        pthread_mutex_unlock(&mutex);
        sem_post(&full_slots);
    }
    return NULL;
}

static void *consume(void *unused)
{
    (void)unused;
    for (int expected = 1; expected <= ITEMS; ++expected) {
        take(&full_slots);
        pthread_mutex_lock(&mutex);
        int item = buffer[head];
        head = (head + 1) % CAPACITY;
        printf("Consumed %d   slots used: %d/%d\n", item, --used, CAPACITY);
        pthread_mutex_unlock(&mutex);
        sem_post(&empty_slots);
        if (item != expected) { fputs("FIFO order violated\n", stderr); exit(EXIT_FAILURE); }
    }
    return NULL;
}

int main(void)
{
    pthread_t producer, consumer;
    if (sem_init(&empty_slots, 0, CAPACITY) || sem_init(&full_slots, 0, 0)) {
        perror("sem_init");
        return EXIT_FAILURE;
    }
    int error = pthread_create(&producer, NULL, produce, NULL);
    if (!error) error = pthread_create(&consumer, NULL, consume, NULL);
    if (error) { fprintf(stderr, "pthread_create: %s\n", strerror(error)); return EXIT_FAILURE; }
    pthread_join(producer, NULL);
    pthread_join(consumer, NULL);
    sem_destroy(&full_slots);
    sem_destroy(&empty_slots);
    pthread_mutex_destroy(&mutex);
    printf("All %d items consumed in FIFO order; buffer occupancy: %d.\n", ITEMS, used);
    return used != 0;
}
