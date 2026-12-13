#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#define MIN(a, b) ((a) < (b) ? (a) : (b))

double get_time_in_seconds(struct timespec start, struct timespec end) {
    double time_elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    return time_elapsed;
}

// Cache-Tiled / Blocked Approach
void multiply_tiled(int n, int b_size, double *A, double *B, double *C) {
    memset(C, 0, n * n * sizeof(double));
    
    // OUTER LOOPS: Stepping tile-by-tile
    for (int i = 0; i < n; i += b_size) {
        for (int j = 0; j < n; j += b_size) {
            for (int k = 0; k < n; k += b_size) {
                
                // INNER LOOPS: Standard math restricted strictly to the current tile
                for (int ii = i; ii < MIN(i + b_size, n); ii++) {
                    for (int jj = j; jj < MIN(j + b_size, n); jj++) {
                        for (int kk = k; kk < MIN(k + b_size, n); kk++) {
                            C[ii * n + jj] += A[ii * n + kk] * B[kk * n + jj];
                        }
                    }
                }
                
            }
        }
    }
}

void run_benchmark(int n, int b_size) {
    double *A = (double *)malloc(n * n * sizeof(double));
    double *B = (double *)malloc(n * n * sizeof(double));
    double *C = (double *)malloc(n * n * sizeof(double));
    
    if (A == NULL  B == NULL  C == NULL) {
        printf("Memory allocation failed for size %d!\n", n);
        free(A); free(B); free(C);
        return;
    }
    
    srand(1);
    for(int i = 0; i < n * n; i++) {
        A[i] = (double)(rand() % 100);
        B[i] = (double)(rand() % 100);
    }
    
    double total_flops = 2.0 * (double)n * (double)n * (double)n;
    struct timespec start, end; 
    
    // Benchmarking Tiled Method
    clock_gettime(CLOCK_MONOTONIC, &start);
    multiply_tiled(n, b_size, A, B, C);
    clock_gettime(CLOCK_MONOTONIC, &end);
    
    double time_tiled = get_time_in_seconds(start, end);
    double gflops_tiled = (total_flops / time_tiled) / 1e9;
    
    // Print results for this block size
    printf("%-6d | %-8d | %-12.4f | %-12.4f\n", 
           n, b_size, time_tiled, gflops_tiled);
    
    free(A); free(B); free(C);
}

int main() {
    printf("%-6s | %-8s | %-12s | %-12s\n", 
           "N", "B_SIZE", "Time (s)", "GFLOPS");
    printf("--------------------------------------------------\n");
    
    int n = 3000; // Keeping N constant to test different Block Sizes
    
    // Testing powers of 2 for block sizes, plus a random odd size (50) for fun
    int block_sizes[] = {4, 8, 16, 32, 50, 64, 128, 256};
    int num_sizes = sizeof(block_sizes) / sizeof(block_sizes[0]);
    
    for (int i = 0; i < num_sizes; i++) {
        run_benchmark(n, block_sizes[i]);
    }
    
    return 0;
}
