#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <openssl/evp.h>
#include <openssl/sha.h>
#include <openssl/aes.h>
#include <openssl/ripemd.h>

// Passphrase format: XXXX-XXXX-XXXX-XXXX-XXXX
#define PASSPHRASE_LENGTH 23
#define PASSPHRASE_CHARS "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
#define PASSPHRASE_CHARS_COUNT 36

// BIP-38 constants
#define BIP38_MAGIC_BYTES 0x0142
#define BIP38_FLAG_BYTE_COMPRESSED 0x20
#define BIP38_FLAG_BYTE_LOTSEQUENCE 0x04
#define BIP38_FLAG_BYTE_EC_MULTIPLIED 0x08

// Bitcoin constants
#define PRIVATE_KEY_LENGTH 32
#define PUBLIC_KEY_LENGTH 65
#define ADDRESS_LENGTH 25

// Base58 encoding table
static const char* base58_chars = "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";

// Generate passphrase from index
void generatePassphrase(unsigned long long index, char* passphrase) {
    // Generate passphrase in format XXXX-XXXX-XXXX-XXXX-XXXX
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 4; j++) {
            int char_idx = (index >> (i * 4 + j) * 6) & 0x3F;
            if (char_idx >= PASSPHRASE_CHARS_COUNT) char_idx = char_idx % PASSPHRASE_CHARS_COUNT;
            passphrase[i * 5 + j] = PASSPHRASE_CHARS[char_idx];
        }
        if (i < 4) passphrase[i * 5 + 4] = '-';
    }
    passphrase[PASSPHRASE_LENGTH - 1] = '\0';
}

// Base58 decode function
int base58_decode(const char* str, unsigned char* result, int maxlen) {
    int zeros = 0, length = 0;
    while (*str == '1') {
        zeros++;
        str++;
    }
    
    int size = strlen(str) * 733 / 1000 + 1;
    unsigned char* b256 = (unsigned char*)malloc(size);
    memset(b256, 0, size);
    
    while (*str) {
        int carry = strchr(base58_chars, *str) - base58_chars;
        int i = size - 1;
        for (unsigned char* it = b256 + size - 1; (carry != 0 || i > length) && (it != b256 - 1); it--, i--) {
            carry += 58 * (*it);
            *it = carry % 256;
            carry /= 256;
        }
        length = i;
        str++;
    }
    
    int it = size - length;
    while (it != size && !b256[it])
        it++;
    
    int result_size = zeros + size - it;
    if (result_size > maxlen) {
        free(b256);
        return 0;
    }
    
    memset(result, 0, zeros);
    memcpy(result + zeros, b256 + it, size - it);
    free(b256);
    return result_size;
}

// Base58 encode function
void base58_encode(const unsigned char* data, int length, char* result) {
    int zeros = 0;
    while (zeros < length && data[zeros] == 0) {
        zeros++;
    }
    
    int size = (length - zeros) * 138 / 100 + 1;
    unsigned char* b58 = (unsigned char*)malloc(size);
    memset(b58, 0, size);
    
    for (int i = zeros; i < length; i++) {
        int carry = data[i];
        int i_b58 = size - 1;
        for (unsigned char* it = b58 + size - 1; (carry != 0 || i_b58 > length - (length - zeros)) && (it != b58 - 1); it--, i_b58--) {
            carry += 256 * (*it);
            *it = carry % 58;
            carry /= 256;
        }
    }
    
    int it = size - (length - zeros);
    while (it != size && !b58[it])
        it++;
    
    int result_idx = 0;
    while (zeros-- > 0) {
        result[result_idx++] = '1';
    }
    while (it != size) {
        result[result_idx++] = base58_chars[b58[it++]];
    }
    result[result_idx] = '\0';
    
    free(b58);
}

// SHA256 function
void sha256(const unsigned char* data, int length, unsigned char* hash) {
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    EVP_DigestInit_ex(ctx, EVP_sha256(), NULL);
    EVP_DigestUpdate(ctx, data, length);
    EVP_DigestFinal_ex(ctx, hash, NULL);
    EVP_MD_CTX_free(ctx);
}

// RIPEMD160 function
void ripemd160(const unsigned char* data, int length, unsigned char* hash) {
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    EVP_DigestInit_ex(ctx, EVP_ripemd160(), NULL);
    EVP_DigestUpdate(ctx, data, length);
    EVP_DigestFinal_ex(ctx, hash, NULL);
    EVP_MD_CTX_free(ctx);
}

// Generate Bitcoin address from private key (simplified)
void generateBitcoinAddress(const unsigned char* private_key, char* address) {
    // Generate public key (simplified - in real implementation use proper EC operations)
    unsigned char public_key[PUBLIC_KEY_LENGTH];
    public_key[0] = 0x04; // Uncompressed public key
    
    // For demo purposes, we'll use a simplified approach
    // In reality, you would use OpenSSL EC operations
    memcpy(public_key + 1, private_key, 32);
    memcpy(public_key + 33, private_key, 32);
    
    // SHA256
    unsigned char sha256_hash[32];
    sha256(public_key, PUBLIC_KEY_LENGTH, sha256_hash);
    
    // RIPEMD160
    unsigned char ripemd160_hash[20];
    ripemd160(sha256_hash, 32, ripemd160_hash);
    
    // Add version byte (0x00 for mainnet)
    unsigned char address_bytes[ADDRESS_LENGTH];
    address_bytes[0] = 0x00;
    memcpy(address_bytes + 1, ripemd160_hash, 20);
    
    // Double SHA256 for checksum
    unsigned char checksum[32];
    sha256(address_bytes, 21, checksum);
    sha256(checksum, 32, checksum);
    
    // Add checksum
    memcpy(address_bytes + 21, checksum, 4);
    
    // Base58 encode
    base58_encode(address_bytes, ADDRESS_LENGTH, address);
}

// BIP-38 decryption function (simplified)
bool decryptBIP38(const char* encrypted_key, const char* passphrase, char* decrypted_wif) {
    // Decode base58 encrypted key
    unsigned char encrypted_data[64];
    int encrypted_len = base58_decode(encrypted_key, encrypted_data, sizeof(encrypted_data));
    if (encrypted_len < 39) return false;
    
    // Check magic bytes
    if (encrypted_data[0] != 0x01 || encrypted_data[1] != 0x42) return false;
    
    // Extract flags
    unsigned char flags = encrypted_data[2];
    bool compressed = (flags & BIP38_FLAG_BYTE_COMPRESSED) != 0;
    bool lotsequence = (flags & BIP38_FLAG_BYTE_LOTSEQUENCE) != 0;
    bool ec_multiplied = (flags & BIP38_FLAG_BYTE_EC_MULTIPLIED) != 0;
    
    if (ec_multiplied) {
        printf("EC multiplied keys not implemented in this version\n");
        return false;
    }
    
    // Extract salt and encrypted data
    unsigned char salt[4];
    memcpy(salt, encrypted_data + 3, 4);
    
    unsigned char encrypted_privkey[32];
    memcpy(encrypted_privkey, encrypted_data + 7, 32);
    
    // Generate scrypt hash (simplified - using SHA256 instead of scrypt)
    unsigned char scrypt_hash[64];
    if (!lotsequence) {
        // Non-EC-multiplied keys
        unsigned char passphrase_bytes[PASSPHRASE_LENGTH];
        memcpy(passphrase_bytes, passphrase, PASSPHRASE_LENGTH);
        
        // Simplified scrypt (in real implementation, use proper scrypt)
        EVP_MD_CTX* md_ctx = EVP_MD_CTX_new();
        EVP_DigestInit_ex(md_ctx, EVP_sha256(), NULL);
        EVP_DigestUpdate(md_ctx, passphrase_bytes, PASSPHRASE_LENGTH);
        EVP_DigestUpdate(md_ctx, salt, 4);
        EVP_DigestFinal_ex(md_ctx, scrypt_hash, NULL);
        EVP_MD_CTX_free(md_ctx);
    }
    
    // Decrypt private key using AES
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    EVP_DecryptInit_ex(ctx, EVP_aes_256_ecb(), NULL, scrypt_hash, NULL);
    
    unsigned char decrypted_key[32];
    int decrypted_len;
    EVP_DecryptUpdate(ctx, decrypted_key, &decrypted_len, encrypted_privkey, 32);
    EVP_CIPHER_CTX_free(ctx);
    
    // Verify the decrypted key by generating address
    char generated_address[50];
    generateBitcoinAddress(decrypted_key, generated_address);
    
    // Check if address matches
    const char* expected_address = "1JxWyNrkgYvgsHu8hVQZqTXEB9RftRGP5m";
    if (strcmp(generated_address, expected_address) == 0) {
        // Convert to WIF format
        unsigned char wif_bytes[37];
        wif_bytes[0] = 0x80; // Mainnet private key
        memcpy(wif_bytes + 1, decrypted_key, 32);
        if (compressed) {
            wif_bytes[33] = 0x01;
            wif_bytes[34] = 0x00;
            wif_bytes[35] = 0x00;
            wif_bytes[36] = 0x00;
        } else {
            wif_bytes[33] = 0x00;
            wif_bytes[34] = 0x00;
            wif_bytes[35] = 0x00;
            wif_bytes[36] = 0x00;
        }
        
        // Add checksum
        unsigned char checksum[32];
        sha256(wif_bytes, compressed ? 34 : 33, checksum);
        sha256(checksum, 32, checksum);
        memcpy(wif_bytes + (compressed ? 34 : 33), checksum, 4);
        
        // Base58 encode
        base58_encode(wif_bytes, compressed ? 38 : 37, decrypted_wif);
        return true;
    }
    
    return false;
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
    printf("BIP-38 Passphrase Brute Force Demo (CPU Version)\n");
    printf("Target: Looking for special patterns in format XXXX-XXXX-XXXX-XXXX-XXXX\n");
    printf("This is a demonstration version with limited search\n");
    
    // Demo: search only first 10 million combinations
    unsigned long long total_combinations = 10000000; // Limited for demo
    printf("Demo: searching first %llu combinations\n", total_combinations);
    
    printf("Starting demo search...\n");
    
    // Main search loop
    unsigned long long current_combination = 0;
    bool found = false;
    time_t start_time = time(NULL);
    int found_count = 0;
    
    while (current_combination < total_combinations && !found) {
        char passphrase[PASSPHRASE_LENGTH];
        generatePassphrase(current_combination, passphrase);
        
        if (testPassphrase(passphrase)) {
            printf("Found interesting pattern: %s\n", passphrase);
            found_count++;
            
            // Stop after finding a few examples
            if (found_count >= 5) {
                found = true;
                break;
            }
        }
        
        current_combination++;
        
        if (current_combination % 1000000 == 0) {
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
        generatePassphrase(test_idx, test_passphrase);
        printf("  %s\n", test_passphrase);
    }
    
    // Calculate total combinations for full search
    unsigned long long full_combinations = 1;
    for (int i = 0; i < 20; i++) {
        full_combinations *= PASSPHRASE_CHARS_COUNT;
    }
    printf("\nFull search would require %llu combinations\n", full_combinations);
    printf("At current rate, full search would take approximately %.0e years\n", 
           (double)full_combinations / (current_combination / difftime(time(NULL), start_time)) / (365.25 * 24 * 3600));
    
    return 0;
}