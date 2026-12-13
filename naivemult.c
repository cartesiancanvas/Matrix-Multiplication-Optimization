#include <stdio.h>
#include <stdlib.h>
#include <time.h>

double get_time_in_seconds(struct timespec start, struct timespec end){
	double time_elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
	return time_elapsed;
}

void multiply_naive(int n, double *A, double *B, double *C){
	double sum = 0.0;
	for(int i = 0; i < n; i++){
		for(int j = 0; j < n; j++){
			sum = 0.0;
			for(int k = 0; k < n; k++){
				sum += A[i * n + k] * B[k * n + j];
			}
			C[i * n + j] = sum;
		}
	}
}

void run_benchmark(int n){
	double *A = (double *)malloc(n * n * sizeof(double));
	double *B = (double *)malloc(n * n * sizeof(double));
	double *C = (double *)malloc(n * n * sizeof(double));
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
    multiply_naive(n, A, B, C);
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
    int sizes[] = {128, 256, 384, 512, 640, 768, 896, 1024};
    int num_sizes = sizeof(sizes) / sizeof(sizes[0]);
	for (int i = 0; i < num_sizes; i++) {
        run_benchmark(sizes[i]);
    }
    return 0;
}
