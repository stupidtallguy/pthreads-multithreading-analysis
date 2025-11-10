#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/time.h>
#include <math.h>
#include <time.h>

// Define M_PI if it's not defined
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Global variables
long long points_inside_circle = 0;
pthread_mutex_t mutex;  // Mutex for thread synchronization

// Thread function to estimate pi
void* estimate_pi_thread(void* arg) {
    long long num_samples = *((long long*)arg);
    long long local_count = 0;

    for (long long i = 0; i < num_samples; i++) {
        double x = ((double) rand() / RAND_MAX) * 2.0 - 1.0;
        double y = ((double) rand() / RAND_MAX) * 2.0 - 1.0;

        if (x * x + y * y <= 1.0) {
            local_count++;
        }
    }

    // Lock mutex before updating global variable
    pthread_mutex_lock(&mutex);
    points_inside_circle += local_count;
    pthread_mutex_unlock(&mutex);

    return NULL;
}

int main(int argc, char *argv[]) {
    long long num_samples = 1000000;  // Default
    int num_threads = 1;  // Default: 1 thread

    if (argc >= 2) {
        num_samples = atoll(argv[1]);
        if (num_samples <= 0) {
            fprintf(stderr, "Invalid number of samples: %s\n", argv[1]);
            return 1;
        }
    }
    if (argc >= 3) {
        num_threads = atoi(argv[2]);
        if (num_threads <= 0) {
            fprintf(stderr, "Invalid number of threads: %s\n", argv[2]);
            return 1;
        }
    }

    // Seed RNG
    srand(time(NULL));

    // Create mutex
    pthread_mutex_init(&mutex, NULL);

    // Number of samples each thread will process
    long long samples_per_thread = num_samples / num_threads;

    // Start timer
    struct timeval start, end;
    gettimeofday(&start, NULL);

    // Create threads
    pthread_t threads[num_threads];
    for (int i = 0; i < num_threads; i++) {
        if (pthread_create(&threads[i], NULL, estimate_pi_thread, &samples_per_thread) != 0) {
            perror("Error creating thread");
            return 1;
        }
    }

    // Wait for all threads to finish
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }

    // End timer
    gettimeofday(&end, NULL);
    double elapsed_sec = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1e6;

    // Calculate pi estimate
    double pi_estimate = 4.0 * (double)points_inside_circle / (double)num_samples;

    // Calculate absolute error
    double abs_error = fabs(pi_estimate - M_PI);

    // Print results
    printf("Number of samples: %lld\n", num_samples);
    printf("Number of threads: %d\n", num_threads);
    printf("Estimated value of pi: %.6f\n", pi_estimate);
    printf("Actual value of pi   : %.6f\n", M_PI);
    printf("Absolute error       : %.6e\n", abs_error);
    printf("Execution time       : %.6f seconds\n", elapsed_sec);

    // Clean up mutex
    pthread_mutex_destroy(&mutex);

    return 0;
}
