#include <pthread.h>
#include <stdalign.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define L1_CACHELINE_SIZE 64 /* in bytes, set to 128 on ARM */

#define BUFFER_SIZE 5
#define NUM_PRODUCERS 2
#define NUM_CONSUMERS 3
#define ITEMS_TO_PRODUCE 5

#define INC_MOD(var, mod) (var = (var + 1 == (mod)) ? 0 : var + 1) /* cause a cmov is better than imul+sar+sub+movsx */

int buffer[BUFFER_SIZE];
int count = 0;
int in = 0;
int out = 0;

pthread_mutex_t mutex;
pthread_cond_t not_full;
pthread_cond_t not_empty;

#ifndef ATOMIC_INT_LOCK_FREE
#warn atomic int is not lock free on this platform
#endif
alignas(L1_CACHELINE_SIZE) _Atomic int production_finished = 0;

void* producer(void* arg) {
    int id = *(int*)arg;
    free(arg);

    for (int i = 0; i < ITEMS_TO_PRODUCE; i++) {
        int item = i + (id * 100);

        pthread_mutex_lock(&mutex);

        while (count == BUFFER_SIZE) {
            pthread_cond_wait(&not_full, &mutex);
        }

        buffer[in] = item;
        INC_MOD(in, BUFFER_SIZE);
        count++;

        pthread_cond_signal(&not_empty);  // should be called in crit section
        pthread_mutex_unlock(&mutex);

        unsigned int seed = (unsigned int)(id * 1234567 + time(NULL));
        int r = rand_r(&seed);
        usleep((r % 500) * 1000);
    }

    return NULL;
}

void* consumer(void* arg) {
    int id = *(int*)arg;
    free(arg);

    while (!atomic_load_explicit(&production_finished, memory_order_acquire)) {
        pthread_mutex_lock(&mutex);

        while (count == 0) {
            // Continue going into sleep or exit entirely since no item is going
            // to be produced anymore, since there are no producers anymore.
            if (atomic_load_explicit(&production_finished,
                                     memory_order_acquire)) {
                pthread_mutex_unlock(&mutex);
                goto consumption_end; /* or pthread_exit(NULL); */
            } else {
                pthread_cond_wait(&not_empty, &mutex);
            }
        }

        int item = buffer[out];
        INC_MOD(out, BUFFER_SIZE);
        count--;

        pthread_cond_signal(&not_full); // should be called in crit section
        pthread_mutex_unlock(&mutex);

        unsigned int seed = (unsigned int)(id * 1234567 + time(NULL));
        int r = rand_r(&seed);

        usleep((r % 700) * 1000);
        printf("Consumer %d consumed %d\n", id, item);
    }

consumption_end:
    return NULL;
}

int main() {
    pthread_t producers[NUM_PRODUCERS];
    pthread_t consumers[NUM_CONSUMERS];

    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&not_full, NULL);
    pthread_cond_init(&not_empty, NULL);

    for (int i = 0; i < NUM_PRODUCERS; i++) {
        int* id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&producers[i], NULL, producer, id);
    }

    for (int i = 0; i < NUM_CONSUMERS; i++) {
        int* id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&consumers[i], NULL, consumer, id);
    }

    for (int i = 0; i < NUM_PRODUCERS; i++) {
        pthread_join(producers[i], NULL);
    }

    atomic_store_explicit(&production_finished, 1, memory_order_release);  // Set flag stating that no items will be
                                                                           // produced from now onwards
    pthread_mutex_lock(&mutex); // Make sure no consumer goes into crit section
    pthread_cond_broadcast(&not_empty); // Wakeup asleep consumers who have gone into crit section
                                        // (they havn't locked the mutex since they're in
                                        // pthread_cond_wait)
    pthread_mutex_unlock(&mutex); // Unlock to allow consumers to exit pthread_cond_wait, one by
                                  // one after each calls pthread_mutex_unlock

    for (int i = 0; i < NUM_CONSUMERS; i++) {
        pthread_join(consumers[i], NULL);
    }

    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&not_full);
    pthread_cond_destroy(&not_empty);

    printf("Final count: %i\n", count);

    return 0;
}
