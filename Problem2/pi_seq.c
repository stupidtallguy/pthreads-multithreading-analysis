#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>   // for gettimeofday
#include <math.h>
#include <time.h>


#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

double estimate_pi(long long num_samples) {
    long long points_inside_circle = 0;

    for (long long i = 0; i < num_samples; i++) {
        double x = ((double) rand() / RAND_MAX) * 2.0 - 1.0;
        double y = ((double) rand() / RAND_MAX) * 2.0 - 1.0;

        if (x * x + y * y <= 1.0) {
            points_inside_circle++;
        }
    }

    return 4.0 * (double)points_inside_circle / (double)num_samples;
}

int main(int argc, char *argv[]) {
    long long num_samples = 1000000;  // default

    if (argc >= 2) {
        num_samples = atoll(argv[1]);
        if (num_samples <= 0) {
            fprintf(stderr, "Invalid number of samples: %s\n", argv[1]);
            return 1;
        }
    }

    // Seed RNG
    srand(time(NULL));

    struct timeval start, end;

    
    gettimeofday(&start, NULL);

    double pi_estimate = estimate_pi(num_samples);

    
    gettimeofday(&end, NULL);

    
    double elapsed_sec =
        (end.tv_sec - start.tv_sec) +
        (end.tv_usec - start.tv_usec) / 1e6;

    double abs_error = fabs(pi_estimate - M_PI);

    printf("Number of samples: %lld\n", num_samples);
    printf("Estimated value of pi: %.6f\n", pi_estimate);
    printf("Actual value of pi   : %.6f\n", M_PI);
    printf("Absolute error       : %.6e\n", abs_error);
    printf("Execution time       : %.6f seconds\n", elapsed_sec);

    return 0;
}
