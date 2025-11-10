#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/time.h>
#include <math.h>
#include <time.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Global mutex for synchronization
pthread_mutex_t mutex;  

// Function to generate random points with thread-local counter and random seed
void* estimate_pi_thread(void* arg) {
    long long num_samples = *((long long*)arg);
    long long thread_local_count = 0;
    unsigned int seed = pthread_self();  // Use thread ID for random seed

    // Allocate a byte array for thread-local storage
    unsigned char *result_array = (unsigned char*) malloc(num_samples * sizeof(unsigned char));
    
    for (long long i = 0; i < num_samples; i++) {
        double x = ((double) rand_r(&seed) / RAND_MAX) * 2.0 - 1.0;
        double y = ((double) rand_r(&seed) / RAND_MAX) * 2.0 - 1.0;

        // Store the result in the byte array (0 = outside circle, 1 = inside circle)
        if (x * x + y * y <= 1.0) {
            result_array[i] = 1;  // Inside the circle
            thread_local_count++;
        } else {
            result_array[i] = 0;  // Outside the circle
        }
    }

    // Update the global counter using mutex
    pthread_mutex_lock(&mutex);
    *((long long*)arg) += thread_local_count;  // Adding thread-local count to global counter
    pthread_mutex_unlock(&mutex);

    free(result_array); // Free allocated memory for the thread-local result array
    return NULL;
}

int main(int argc, char *argv[]) {
    long long num_samples = 1000000;  // Default number of samples
    int num_threads = 1;  // Default number of threads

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

    // Initialize the global counter
    long long points_inside_circle_global = 0;

    // Timing start
    struct timeval start, end;
    gettimeofday(&start, NULL);

    // Number of samples each thread will process
    long long samples_per_thread = num_samples / num_threads;

    // Create threads
    pthread_t threads[num_threads];
    for (int i = 0; i < num_threads; i++) {
        if (pthread_create(&threads[i], NULL, estimate_pi_thread, &points_inside_circle_global) != 0) {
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
    double pi_estimate = 4.0 * (double)points_inside_circle_global / (double)num_samples;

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
