#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define BUFFER_SIZE 5
#define NUM_PRODUCERS 2
#define NUM_CONSUMERS 3
#define ITEMS_TO_PRODUCE 5

int buffer[BUFFER_SIZE];
int count = 0;
int in = 0;
int out = 0;

pthread_mutex_t mutex;
pthread_cond_t not_full;
pthread_cond_t not_empty;

void* producer(void* arg) {
    int id = *(int*)arg;
    free(arg);

    for (int i = 0; i < ITEMS_TO_PRODUCE; i++) {
        int item = i + (id * 100); // unique-ish item per producer

        pthread_mutex_lock(&mutex);

        // BUG 1 FIX: use while instead of if
        while (count == BUFFER_SIZE) {
            pthread_cond_wait(&not_full, &mutex);
        }

        // Add item to buffer
        buffer[in] = item;
        in = (in + 1) % BUFFER_SIZE;
        count++;
        printf("Producer %d produced %d\n", id, item);

        pthread_mutex_unlock(&mutex);
        // Signal that buffer is not empty
        pthread_cond_signal(&not_empty);

        // Random delay (still using rand(), Bug 4 not fixed yet)
        usleep((rand() % 500) * 1000);
    }

    return NULL;
}

void* consumer(void* arg) {
    int id = *(int*)arg;
    free(arg);

    while (1) {
        pthread_mutex_lock(&mutex);

        // BUG 1 FIX: use while instead of if
        while (count == 0) {
            pthread_cond_wait(&not_empty, &mutex);
        }

        // Remove item from buffer
        int item = buffer[out];
        out = (out + 1) % BUFFER_SIZE;
        count--;

        pthread_mutex_unlock(&mutex);
        // Signal that buffer is not full
        pthread_cond_signal(&not_full);

        // Simulate processing time outside critical section
        sleep(1);
        printf("Consumer %d consumed %d\n", id, item);

        usleep((rand() % 700) * 1000);
    }

    return NULL;
}

int main() {
    pthread_t producers[NUM_PRODUCERS];
    pthread_t consumers[NUM_CONSUMERS];

    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&not_full, NULL);
    pthread_cond_init(&not_empty, NULL);

    // create producers
    for (int i = 0; i < NUM_PRODUCERS; i++) {
        int* id = malloc(sizeof(int));
        if (!id) {
            perror("malloc");
            exit(1);
        }
        *id = i + 1;
        pthread_create(&producers[i], NULL, producer, id);
    }

    // create consumers
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        int* id = malloc(sizeof(int));
        if (!id) {
            perror("malloc");
            exit(1);
        }
        *id = i + 1;
        pthread_create(&consumers[i], NULL, consumer, id);
    }

    // wait for producers to finish
    for (int i = 0; i < NUM_PRODUCERS; i++) {
        pthread_join(producers[i], NULL);
    }

    // NOTE: Consumers still run indefinitely in this version.
    // For Task 1, we leave this as-is (this is Bug 3: unsafe shutdown).
    sleep(5);

    for (int i = 0; i < NUM_CONSUMERS; i++) {
        pthread_cancel(consumers[i]);   // still unsafe, on purpose for Task 1
    }

    // In the original buggy code, there was no join here; we keep that behavior
    // to preserve Bug 3 for your report.

    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&not_full);
    pthread_cond_destroy(&not_empty);

    return 0;
}
