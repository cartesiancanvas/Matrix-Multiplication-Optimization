#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// Reduced accesses because true RAM misses are VERY slow
#define TOTAL_ACCESSES 50000000 

int main(void)
{
    int sizes[] = { 
        1024,      // 4 KB (Fits L1)
        4096,      // 16 KB (Fits L1)
        16384,     // 65 KB (Boundary L1/L2)
        65536,     // 256 KB (Fits L2)
        262144,    // 1 MB (Fits L3)
        1048576,   // 4 MB (Boundary L3)
        4194304,   // 16 MB (Spills to RAM)
        16777216   // 64 MB (Definitely RAM)
    };
    
    int number_of_sizes = sizeof(sizes) / sizeof(sizes[0]);
    srand(12345); // Seed for reproducibility

    for (int s = 0; s < number_of_sizes; s++)
    {
        int SIZE = sizes[s];
        int *array = malloc(SIZE * sizeof(int));
        int *indices = malloc(SIZE * sizeof(int));

        if (array == NULL || indices == NULL) return 1;

        // Create an array of sequential indices
        for (int i = 0; i < SIZE; i++) {
            indices[i] = i;
        }

        // Fisher-Yates shuffle to randomize the indices
        for (int i = SIZE - 1; i > 0; i--) {
            int j = rand() % (i + 1);
            int temp = indices[i];
            indices[i] = indices[j];
            indices[j] = temp;
        }

        // Build a massive, random, single-cycle linked list inside the array
        // Each element holds the index of the NEXT random element to visit
        for (int i = 0; i < SIZE - 1; i++) {
            array[indices[i]] = indices[i + 1];
        }
        array[indices[SIZE - 1]] = indices[0]; // Close the loop

        volatile int current_index = 0; 
        
        clock_t start = clock();

        // The Pointer Chasing Loop
        // The prefetcher cannot predict 'current_index'
        for (int i = 0; i < TOTAL_ACCESSES; ++i) {
            current_index = array[current_index]; 
        }

        clock_t end = clock();
        double time_taken = (double)(end - start) / CLOCKS_PER_SEC;

        double memory_kb = (SIZE * sizeof(int)) / 1024.0;
        double memory_mb = memory_kb / 1024.0;

        printf("SIZE = %8d | Memory = %10.2f KB (%6.2f MB) | Time = %.6f sec\n", 
               SIZE, memory_kb, memory_mb, time_taken);

        free(array);
        free(indices);
    }

    return 0;
}
