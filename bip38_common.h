#pragma once

// Windows compatibility
#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <unistd.h>
#endif

// Standard includes
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

// CUDA includes
#include <cuda_runtime.h>
#include <device_launch_parameters.h>

// OpenSSL includes
#include <openssl/evp.h>
#include <openssl/sha.h>
#include <openssl/aes.h>
#include <openssl/rand.h>
#include <openssl/bio.h>
#include <openssl/buffer.h>
#include <openssl/base64.h>
#include <openssl/ripemd.h>

// BIP-38 constants
#define BIP38_MAGIC_BYTES 0x0142
#define BIP38_FLAG_BYTE_COMPRESSED 0x20
#define BIP38_FLAG_BYTE_LOTSEQUENCE 0x04
#define BIP38_FLAG_BYTE_EC_MULTIPLIED 0x08

// Passphrase format: XXXX-XXXX-XXXX-XXXX-XXXX
#define PASSPHRASE_LENGTH 23
#define PASSPHRASE_CHARS "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
#define PASSPHRASE_CHARS_COUNT 36

// Bitcoin constants
#define PRIVATE_KEY_LENGTH 32
#define PUBLIC_KEY_LENGTH 65
#define ADDRESS_LENGTH 25

// Windows-specific macros
#ifdef _WIN32
#define SLEEP_MS(ms) Sleep(ms)
#define GET_TIME() GetTickCount64()
#else
#define SLEEP_MS(ms) usleep((ms) * 1000)
#define GET_TIME() (unsigned long long)time(NULL) * 1000
#endif

// Error handling macros
#define CUDA_CHECK(call) \
    do { \
        cudaError_t err = call; \
        if (err != cudaSuccess) { \
            fprintf(stderr, "CUDA error at %s:%d - %s\n", __FILE__, __LINE__, cudaGetErrorString(err)); \
            exit(1); \
        } \
    } while(0)

// Common function declarations
extern "C" {
    // Base58 functions
    int base58_decode(const char* str, unsigned char* result, int maxlen);
    void base58_encode(const unsigned char* data, int length, char* result);
    
    // Hash functions
    void sha256(const unsigned char* data, int length, unsigned char* hash);
    void ripemd160(const unsigned char* data, int length, unsigned char* hash);
    
    // Bitcoin functions
    void generateBitcoinAddress(const unsigned char* private_key, char* address);
    
    // BIP-38 functions
    bool decryptBIP38(const char* encrypted_key, const char* passphrase, char* decrypted_wif);
    
    // Utility functions
    void generatePassphrase(unsigned long long index, char* passphrase);
    bool testPassphrase(const char* passphrase);
}

// CUDA kernel declarations
__global__ void generatePassphrases(char* passphrases, unsigned long long* indices, int batch_size);