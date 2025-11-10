#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/time.h>
#include <math.h>
#include <time.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct {
    long long num_samples;   // samples this thread will process
    unsigned int seed;       // per-thread RNG seed
    long long inside_count;  // result: points inside circle
} ThreadData;

void *estimate_pi_thread(void *arg) {
    ThreadData *td = (ThreadData *)arg;
    long long local_inside = 0;
    unsigned int seed = td->seed;

    for (long long i = 0; i < td->num_samples; i++) {
        double x = ((double)rand_r(&seed) / RAND_MAX) * 2.0 - 1.0;
        double y = ((double)rand_r(&seed) / RAND_MAX) * 2.0 - 1.0;

        if (x * x + y * y <= 1.0) {
            local_inside++;
        }
    }

    td->inside_count = local_inside;
    td->seed = seed; // not really needed, but keeps RNG state if you ever reuse
    return NULL;
}

int main(int argc, char *argv[]) {
    long long num_samples = 1000000; // default
    int num_threads = 4;             // default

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

    // optional fixed seed for reproducibility: change 1234 to time(NULL) if you want variability
    unsigned int base_seed = 1234;

    pthread_t *threads = malloc(num_threads * sizeof(pthread_t));
    ThreadData *tdata = malloc(num_threads * sizeof(ThreadData));
    if (!threads || !tdata) {
        perror("malloc");
        return 1;
    }

    // divide work statically among threads (handle remainder)
    long long base = num_samples / num_threads;
    long long rem  = num_samples % num_threads;

    for (int i = 0; i < num_threads; i++) {
        tdata[i].num_samples = base + (i < rem ? 1 : 0);
        tdata[i].inside_count = 0;
        tdata[i].seed = base_seed + i * 17; // different seed per thread
    }

    struct timeval start, end;
    gettimeofday(&start, NULL);

    for (int i = 0; i < num_threads; i++) {
        if (pthread_create(&threads[i], NULL, estimate_pi_thread, &tdata[i]) != 0) {
            perror("pthread_create");
            return 1;
        }
    }

    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }

    gettimeofday(&end, NULL);
    double elapsed_sec =
        (end.tv_sec - start.tv_sec) +
        (end.tv_usec - start.tv_usec) / 1e6;

    long long total_inside = 0;
    for (int i = 0; i < num_threads; i++) {
        total_inside += tdata[i].inside_count;
    }

    double pi_estimate = 4.0 * (double)total_inside / (double)num_samples;
    double abs_error = fabs(pi_estimate - M_PI);

    printf("Number of samples : %lld\n", num_samples);
    printf("Number of threads : %d\n", num_threads);
    printf("Estimated pi      : %.6f\n", pi_estimate);
    printf("Actual pi         : %.6f\n", M_PI);
    printf("Absolute error    : %.6e\n", abs_error);
    printf("Execution time    : %.6f seconds\n", elapsed_sec);

    free(threads);
    free(tdata);
    return 0;
}
