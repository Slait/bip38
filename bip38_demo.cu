#include <cuda_runtime.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Passphrase format: XXXX-XXXX-XXXX-XXXX-XXXX
#define PASSPHRASE_LENGTH 23
#define PASSPHRASE_CHARS "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
#define PASSPHRASE_CHARS_COUNT 36

// CUDA kernel for generating passphrases
__global__ void generatePassphrases(char* passphrases, unsigned long long* indices, int batch_size) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx >= batch_size) return;
    
    unsigned long long passphrase_idx = indices[idx];
    char* passphrase = &passphrases[idx * PASSPHRASE_LENGTH];
    
    // Generate passphrase in format XXXX-XXXX-XXXX-XXXX-XXXX
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 4; j++) {
            int char_idx = (passphrase_idx >> (i * 4 + j) * 6) & 0x3F;
            if (char_idx >= PASSPHRASE_CHARS_COUNT) char_idx = char_idx % PASSPHRASE_CHARS_COUNT;
            passphrase[i * 5 + j] = PASSPHRASE_CHARS[char_idx];
        }
        if (i < 4) passphrase[i * 5 + 4] = '-';
    }
    passphrase[PASSPHRASE_LENGTH - 1] = '\0';
}

// Simple test function to check if passphrase matches a known pattern
bool testPassphrase(const char* passphrase) {
    // For demo purposes, let's look for patterns
    // This is just a demonstration - in real scenario you would decrypt BIP-38
    
    // Check if it contains "TEST" pattern
    if (strstr(passphrase, "TEST") != NULL) {
        return true;
    }
    
    // Check if it's a simple pattern like "AAAA-AAAA-AAAA-AAAA-AAAA"
    bool all_same = true;
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 4; j++) {
            if (passphrase[i * 5 + j] != passphrase[0]) {
                all_same = false;
                break;
            }
        }
        if (!all_same) break;
    }
    if (all_same) {
        return true;
    }
    
    // Check for sequential pattern like "1234-5678-9ABC-DEF0-1234"
    if (strstr(passphrase, "1234") != NULL && strstr(passphrase, "5678") != NULL) {
        return true;
    }
    
    return false;
}

int main() {
    printf("BIP-38 Passphrase Brute Force Demo\n");
    printf("Target: Looking for special patterns in format XXXX-XXXX-XXXX-XXXX-XXXX\n");
    printf("This is a demonstration version with limited search\n");
    
    // CUDA setup
    int device_count;
    cudaGetDeviceCount(&device_count);
    if (device_count == 0) {
        printf("No CUDA devices found\n");
        return 1;
    }
    
    cudaSetDevice(0);
    
    // Get device properties
    cudaDeviceProp prop;
    cudaGetDeviceProperties(&prop, 0);
    printf("Using GPU: %s\n", prop.name);
    printf("Compute Capability: %d.%d\n", prop.major, prop.minor);
    
    // Demo: search only first 100 million combinations
    unsigned long long total_combinations = 100000000; // Limited for demo
    printf("Demo: searching first %llu combinations\n", total_combinations);
    
    // Batch size for GPU processing
    const int batch_size = 1000000;
    const int threads_per_block = 256;
    const int blocks_per_grid = (batch_size + threads_per_block - 1) / threads_per_block;
    
    // Allocate memory
    char* d_passphrases;
    unsigned long long* d_indices;
    char* h_passphrases = (char*)malloc(batch_size * PASSPHRASE_LENGTH);
    unsigned long long* h_indices = (unsigned long long*)malloc(batch_size * sizeof(unsigned long long));
    
    cudaMalloc(&d_passphrases, batch_size * PASSPHRASE_LENGTH);
    cudaMalloc(&d_indices, batch_size * sizeof(unsigned long long));
    
    printf("Starting demo search...\n");
    printf("Batch size: %d\n", batch_size);
    printf("Threads per block: %d\n", threads_per_block);
    printf("Blocks per grid: %d\n", blocks_per_grid);
    
    // Main search loop
    unsigned long long current_combination = 0;
    bool found = false;
    time_t start_time = time(NULL);
    int found_count = 0;
    
    while (current_combination < total_combinations && !found) {
        // Generate batch indices
        for (int i = 0; i < batch_size; i++) {
            h_indices[i] = current_combination + i;
        }
        
        // Copy to GPU
        cudaMemcpy(d_indices, h_indices, batch_size * sizeof(unsigned long long), cudaMemcpyHostToDevice);
        
        // Generate passphrases on GPU
        generatePassphrases<<<blocks_per_grid, threads_per_block>>>(
            d_passphrases, d_indices, batch_size);
        
        // Copy back to host
        cudaMemcpy(h_passphrases, d_passphrases, batch_size * PASSPHRASE_LENGTH, cudaMemcpyDeviceToHost);
        
        // Check each passphrase
        for (int i = 0; i < batch_size; i++) {
            char* passphrase = &h_passphrases[i * PASSPHRASE_LENGTH];
            if (testPassphrase(passphrase)) {
                printf("Found interesting pattern: %s\n", passphrase);
                found_count++;
                
                // Stop after finding a few examples
                if (found_count >= 5) {
                    found = true;
                    break;
                }
            }
        }
        
        current_combination += batch_size;
        
        if (current_combination % 10000000 == 0) {
            time_t current_time = time(NULL);
            double elapsed = difftime(current_time, start_time);
            double rate = current_combination / elapsed;
            
            printf("Processed %llu combinations (%.2f%%)\n", 
                   current_combination, 
                   (double)current_combination / total_combinations * 100);
            printf("Rate: %.0f combinations/sec\n", rate);
            printf("Found patterns so far: %d\n", found_count);
        }
    }
    
    printf("Demo completed. Found %d interesting patterns.\n", found_count);
    
    // Show some example passphrases
    printf("\nExample passphrases generated:\n");
    for (int i = 0; i < 10; i++) {
        unsigned long long test_idx = i * 1000000;
        char test_passphrase[PASSPHRASE_LENGTH];
        
        // Generate a few example passphrases
        for (int j = 0; j < 5; j++) {
            for (int k = 0; k < 4; k++) {
                int char_idx = (test_idx >> (j * 4 + k) * 6) & 0x3F;
                if (char_idx >= PASSPHRASE_CHARS_COUNT) char_idx = char_idx % PASSPHRASE_CHARS_COUNT;
                test_passphrase[j * 5 + k] = PASSPHRASE_CHARS[char_idx];
            }
            if (j < 4) test_passphrase[j * 5 + 4] = '-';
        }
        test_passphrase[PASSPHRASE_LENGTH - 1] = '\0';
        
        printf("  %s\n", test_passphrase);
    }
    
    // Cleanup
    free(h_passphrases);
    free(h_indices);
    cudaFree(d_passphrases);
    cudaFree(d_indices);
    
    return 0;
}