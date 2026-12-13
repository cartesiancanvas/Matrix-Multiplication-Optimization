#include <immintrin.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#define MIN(a, b) ((a) < (b) ? (a) : (b))

double get_time_in_seconds(struct timespec start, struct timespec end) {
    double time_elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
    return time_elapsed;
}

void multiply_tiled_avx2(int n, int b_size, double *A, double *B, double *C) {
    // Initialize C to zero
        for(int i = 0; i < n * n; i++){
            C[i] = 0.0; // Use 0.0 for double precision
        }
    
    // OUTER LOOPS: Stepping tile-by-tile (i, j, k) , only for indexing.
    for (int i = 0; i < n; i += b_size) {
        for (int j = 0; j < n; j += b_size) {
            for (int k = 0; k < n; k += b_size) {
                
                // INNER LOOPS: ii, kk, jj notation
                // Note: kk is placed outside jj to maintain the required SIMD loop reordering
                for (int ii = i; ii < MIN(i + b_size, n); ii++) {
                    for (int kk = k; kk < MIN(k + b_size, n); kk++) {
                        
                        // Broadcast A[ii][kk] into 4 double positions
                        __m256d a_vec = _mm256_set1_pd(A[ii * n + kk]);
                        
                        int jj = j;
                        int jj_max = MIN(j + b_size, n);
                        
                        // AVX2 Loop: stepping jj by 4 within the tile boundaries
                        for (; jj <= jj_max - 4; jj += 4) {
                            __m256d b_vec = _mm256_loadu_pd(&B[kk * n + jj]);
                            __m256d c_vec = _mm256_loadu_pd(&C[ii * n + jj]);
                            
                            c_vec = _mm256_fmadd_pd(a_vec, b_vec, c_vec);
                            
                            _mm256_storeu_pd(&C[ii * n + jj], c_vec);
                        }
                        
                        // Fringe Loop: picking up jj where the AVX2 loop left off
                        for (; jj < jj_max; jj++) {
                            C[ii * n + jj] += A[ii * n + kk] * B[kk * n + jj];
                        }
                    }
                }
                
            }
        }
    }
}

void run_benchmark(int n, int b_size) {
    size_t bytes = n * n * sizeof(double);
    double *A = (double *)aligned_alloc(32, bytes);
    double *B = (double *)aligned_alloc(32, bytes);
    double *C = (double *)aligned_alloc(32, bytes);
    
    if (A == NULL || B == NULL || C == NULL) {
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
    
    clock_gettime(CLOCK_MONOTONIC, &start);
    multiply_tiled_avx2(n, b_size, A, B, C);
    clock_gettime(CLOCK_MONOTONIC, &end);
    
    double time_tiled = get_time_in_seconds(start, end);
    double gflops_tiled = (total_flops / time_tiled) / 1e9;
    
    printf("%-6d | %-8d | %-12.4f | %-12.4f\n", 
           n, b_size, time_tiled, gflops_tiled);
    
    free(A); free(B); free(C);
}

int main() {
    printf("%-6s | %-8s | %-12s | %-12s\n", 
           "N", "B_SIZE", "Time (s)", "GFLOPS");
    printf("--------------------------------------------------\n");
    
	int b_size = 16; 
	// Array of different N sizes to test
	int sizes[] = {100, 200, 300, 400, 500, 600, 700, 800, 900, 1000, 2000, 3000, 6000};
	int num_sizes = sizeof(sizes) / sizeof(sizes[0]);
    
    for (int i = 0; i < num_sizes; i++) {
        run_benchmark(sizes[i], b_size);
    }
    
    return 0;
}
