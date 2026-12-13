#include <immintrin.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

double get_time_in_seconds(struct timespec start, struct timespec end){
	double time_elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
	return time_elapsed;
}

void vector_multiply(int n, double *A, double *B, double *C){
	for(int i = 0; i < n * n; i++){
		C[i] = 0.0f;
	}
	for(int i = 0; i < n; i++){
		for(int k = 0; k < n; k++){
			// We get A[i][k] and copy it in 4 positions.
			__m256d a_vec = _mm256_set1_pd(A[i * n + k]);
			//We want to process 4 doubles at the same time.
			for(int j = 0; j <= n - 4; j += 4){
				//We load 4 doubles from B.
				__m256d b_vec = _mm256_loadu_pd(&B[k * n + j]);
				//We load 4 doubles from C.
				__m256d c_vec = _mm256_loadu_pd(&C[i * n + j]);
				//C = A * B + C
				c_vec = _mm256_fmadd_pd(a_vec, b_vec, c_vec);
				//We store 4 doubles back in matrix C.
				_mm256_storeu_pd(&C[i * n + j], c_vec);
			}
			for(int j = (n / 4) * 4; j < n; j++){
				C[i * n + j] += A[i * n + k] * B[k * n + j];
			}
		}
	}
}

void run_benchmark(int n){
	size_t bytes = n * n * sizeof(double);
	double *A = (double *)aligned_alloc(32, bytes);
	double *B = (double *)aligned_alloc(32, bytes);
	double *C = (double *)aligned_alloc(32, bytes);

    if (A == NULL || B == NULL || C == NULL) {
        printf("Memory allocation failed for size %d!\n", n);
        free(A);
        free(B);
        free(C);
        return;
    }
    srand(1);
    for(int i = 0; i < n * n; i++){
    	A[i] = (double)(rand() % 100);
    	B[i] = (double)(rand() % 100);
    }
    struct timespec start, end;	
    clock_gettime(CLOCK_MONOTONIC, &start);
    vector_multiply(n, A, B, C);
    clock_gettime(CLOCK_MONOTONIC, &end);
    double total_flops = 2.0 * (double)n * (double)n * (double)n;
    double time_naive = get_time_in_seconds(start, end);
    double gflops_naive = (total_flops / time_naive) / 1e9;
    printf("%d, %f, %f\n ",n, time_naive, gflops_naive);
    free(A);
    free(B);
    free(C);
}

int main() {
	printf("N, Time, GFLOPS\n");
    int sizes[] = {100, 200, 300, 400, 500, 600, 700, 800, 900, 1000, 2000, 3000, 6000};
    int num_sizes = sizeof(sizes) / sizeof(sizes[0]);
	for (int i = 0; i < num_sizes; i++) {
        run_benchmark(sizes[i]);
    }
    return 0;
}
