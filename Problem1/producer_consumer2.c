#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define BUFFER_SIZE 10
#define NUM_PRODUCERS 5
#define NUM_CONSUMERS 5
#define ITEMS_TO_PRODUCE 50



int buffer[BUFFER_SIZE];
int count = 0;
int in = 0;
int out = 0;

pthread_mutex_t mutex;
pthread_cond_t not_full;
pthread_cond_t not_empty;
volatile int producers_done = 0;  // Flag to indicate when all producers are done

void* producer(void* arg) {
    int id = *(int*)arg;
    free(arg);

    for (int i = 0; i < ITEMS_TO_PRODUCE; i++) {
        int item = i + (id * 100);  // unique item per producer

        pthread_mutex_lock(&mutex);

        while (count == BUFFER_SIZE) {
            pthread_cond_wait(&not_full, &mutex);
        }

        buffer[in] = item;
        in = (in + 1) % BUFFER_SIZE;
        count++;
        printf("Producer %d produced %d\n", id, item);

        pthread_mutex_unlock(&mutex);
        pthread_cond_signal(&not_empty);

        usleep((rand() % 500) * 1000);
    }

    // After all items are produced, signal that the producer is done
    producers_done++;
    pthread_cond_broadcast(&not_empty);  // Wake up consumers if they're waiting

    return NULL;
}

void* consumer(void* arg) {
    int id = *(int*)arg;
    free(arg);

    while (1) {
        pthread_mutex_lock(&mutex);

        // Consumers will wait if the buffer is empty and production is not done
        while (count == 0 && producers_done < NUM_PRODUCERS) {
            pthread_cond_wait(&not_empty, &mutex);
        }

        // If there are no items and all producers are done, exit
        if (count == 0 && producers_done == NUM_PRODUCERS) {
            pthread_mutex_unlock(&mutex);
            break;  // Exit the consumer thread gracefully
        }

        int item = buffer[out];
        out = (out + 1) % BUFFER_SIZE;
        count--;

        pthread_mutex_unlock(&mutex);
        pthread_cond_signal(&not_full);

        sleep(1);  // Simulate processing time outside the critical section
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

    // Create producers
    for (int i = 0; i < NUM_PRODUCERS; i++) {
        int* id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&producers[i], NULL, producer, id);
    }

    // Create consumers
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        int* id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&consumers[i], NULL, consumer, id);
    }

    // Wait for producers to finish
    for (int i = 0; i < NUM_PRODUCERS; i++) {
        pthread_join(producers[i], NULL);
    }

    // Now that producers are done, notify consumers to finish
    pthread_mutex_lock(&mutex);
    producers_done = NUM_PRODUCERS;  // All producers are done
    pthread_cond_broadcast(&not_empty);  // Notify consumers to exit
    pthread_mutex_unlock(&mutex);

    // Wait for consumers to finish
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        pthread_join(consumers[i], NULL);
    }

    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&not_full);
    pthread_cond_destroy(&not_empty);

    return 0;
}
