#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "bitvec.h"
#include "relation.h"

// Test helper to print test results
void print_test_result(const char* test_name, int passed) {
    printf("[%s] %s\n", passed ? "PASS" : "FAIL", test_name);
}

// Test utility function
void test_bv_words_for(void) {
    printf("\n=== Testing bv_words_for() ===\n");
    
    // Test cases
    size_t test_cases[][2] = {
        {0, 0},     // 0 bits -> 0 words
        {1, 1},     // 1 bit -> 1 word
        {64, 1},    // 64 bits -> 1 word
        {65, 2},    // 65 bits -> 2 words
        {128, 2},   // 128 bits -> 2 words
        {129, 3}    // 129 bits -> 3 words
    };
    
    int all_passed = 1;
    for (int i = 0; i < 6; i++) {
        size_t n_bits = test_cases[i][0];
        size_t expected = test_cases[i][1];
        size_t actual = bv_words_for(n_bits);
        int passed = (actual == expected);
        all_passed &= passed;
        printf("  bv_words_for(%zu) = %zu (expected %zu) %s\n", 
               n_bits, actual, expected, passed ? "✓" : "✗");
    }
    
    print_test_result("bv_words_for", all_passed);
}

// Test creation and destruction
void test_bv_creation(void) {
    printf("\n=== Testing BitVec Creation/Destruction ===\n");
    
    // Test bv_make
    BitVec v = bv_make(16);
    int creation_ok = (v.n_bits == 16) && (v.n_words == 1) && (v.w != NULL);
    printf("  Created 16-bit BitVec: n_bits=%zu, n_words=%zu, w=%s\n",
           v.n_bits, v.n_words, v.w ? "allocated" : "null");
    
    // Test that it's initialized to zeros
    int all_zero = 1;
    for (size_t i = 0; i < v.n_bits; i++) {
        if (bv_get(&v, i) != 0) {
            all_zero = 0;
            break;
        }
    }
    printf("  All bits initialized to zero: %s\n", all_zero ? "✓" : "✗");
    
    // Test bv_free
    bv_free(&v);
    int freed_ok = (v.w == NULL) && (v.n_bits == 0) && (v.n_words == 0);
    printf("  After bv_free: n_bits=%zu, n_words=%zu, w=%s\n",
           v.n_bits, v.n_words, v.w ? "not freed!" : "null");
    
    print_test_result("BitVec Creation/Destruction", creation_ok && all_zero && freed_ok);
}

// Test basic bit operations
void test_basic_operations(void) {
    printf("\n=== Testing Basic Bit Operations ===\n");
    
    BitVec v = bv_make(16);
    int all_passed = 1;
    
    // Test bv_set and bv_get
    bv_set(&v, 0);
    bv_set(&v, 5);
    bv_set(&v, 15);
    
    printf("  After setting bits 0, 5, 15: ");
    bv_print_bits(&v);
    
    int set_ok = (bv_get(&v, 0) == 1) && (bv_get(&v, 5) == 1) && (bv_get(&v, 15) == 1);
    int unset_ok = (bv_get(&v, 1) == 0) && (bv_get(&v, 7) == 0);
    all_passed &= set_ok && unset_ok;
    printf("  Set bits correct: %s, Unset bits correct: %s\n", 
           set_ok ? "✓" : "✗", unset_ok ? "✓" : "✗");
    
    // Test bv_reset
    bv_reset(&v, 5);
    printf("  After resetting bit 5: ");
    bv_print_bits(&v);
    
    int reset_ok = (bv_get(&v, 5) == 0) && (bv_get(&v, 0) == 1) && (bv_get(&v, 15) == 1);
    all_passed &= reset_ok;
    printf("  Reset operation correct: %s\n", reset_ok ? "✓" : "✗");
    
    // Test bv_clear
    bv_clear(&v);
    printf("  After bv_clear: ");
    bv_print_bits(&v);
    
    int clear_ok = 1;
    for (size_t i = 0; i < v.n_bits; i++) {
        if (bv_get(&v, i) != 0) {
            clear_ok = 0;
            break;
        }
    }
    all_passed &= clear_ok;
    printf("  Clear operation correct: %s\n", clear_ok ? "✓" : "✗");
    
    bv_free(&v);
    print_test_result("Basic Bit Operations", all_passed);
}

// Test logical operations
void test_logical_operations(void) {
    printf("\n=== Testing Logical Operations ===\n");
    
    BitVec a = bv_make(8);
    BitVec b = bv_make(8);
    BitVec result = bv_make(8);
    
    // Set up test patterns: a = 0b11001100, b = 0b10101010
    bv_set(&a, 2); bv_set(&a, 3); bv_set(&a, 6); bv_set(&a, 7);  // 11001100
    bv_set(&b, 1); bv_set(&b, 3); bv_set(&b, 5); bv_set(&b, 7);  // 10101010
    
    printf("  a = "); bv_print_bits(&a);
    printf("  b = "); bv_print_bits(&b);
    
    int all_passed = 1;
    
    // Test OR operation
    result = bv_make(8);
    bv_or(&result, &a);
    bv_or(&result, &b);
    printf("  a OR b = "); bv_print_bits(&result);
    // Expected: 11101110 (bits 1,2,3,5,6,7 should be set)
    int or_ok = bv_get(&result, 1) && bv_get(&result, 2) && bv_get(&result, 3) && 
                bv_get(&result, 5) && bv_get(&result, 6) && bv_get(&result, 7) &&
                !bv_get(&result, 0) && !bv_get(&result, 4);
    all_passed &= or_ok;
    printf("  OR operation correct: %s\n", or_ok ? "✓" : "✗");
    bv_free(&result);
    
    // Test AND operation
    result = bv_make(8);
    bv_or(&result, &a);  // Copy a to result
    bv_and(&result, &b);
    printf("  a AND b = "); bv_print_bits(&result);
    // Expected: 10001000 (only bits 3,7 should be set)
    int and_ok = bv_get(&result, 3) && bv_get(&result, 7) &&
                 !bv_get(&result, 0) && !bv_get(&result, 1) && !bv_get(&result, 2) &&
                 !bv_get(&result, 4) && !bv_get(&result, 5) && !bv_get(&result, 6);
    all_passed &= and_ok;
    printf("  AND operation correct: %s\n", and_ok ? "✓" : "✗");
    bv_free(&result);
    
    // Test XOR operation
    result = bv_make(8);
    bv_or(&result, &a);  // Copy a to result
    bv_xor(&result, &b);
    printf("  a XOR b = "); bv_print_bits(&result);
    // Expected: 01100110 (bits 1,2,5,6 should be set)
    int xor_ok = bv_get(&result, 1) && bv_get(&result, 2) && bv_get(&result, 5) && bv_get(&result, 6) &&
                 !bv_get(&result, 0) && !bv_get(&result, 3) && !bv_get(&result, 4) && !bv_get(&result, 7);
    all_passed &= xor_ok;
    printf("  XOR operation correct: %s\n", xor_ok ? "✓" : "✗");
    
    bv_free(&a);
    bv_free(&b);
    bv_free(&result);
    print_test_result("Logical Operations", all_passed);
}

// Test comparison operations
void test_comparison_operations(void) {
    printf("\n=== Testing Comparison Operations ===\n");
    
    BitVec a = bv_make(8);
    BitVec b = bv_make(8);
    BitVec c = bv_make(8);
    
    // Set up test patterns
    bv_set(&a, 1); bv_set(&a, 3);           // a = 0b00001010
    bv_set(&b, 1); bv_set(&b, 3); bv_set(&b, 5); // b = 0b00101010 (superset of a)
    bv_set(&c, 0); bv_set(&c, 2);           // c = 0b00000101 (disjoint from a)
    
    printf("  a = "); bv_print_bits(&a);
    printf("  b = "); bv_print_bits(&b);
    printf("  c = "); bv_print_bits(&c);
    
    int all_passed = 1;
    
    // Test subset operation
    int subset_ab = bv_is_subset(&a, &b);  // a ⊆ b should be true
    int subset_ba = bv_is_subset(&b, &a);  // b ⊆ a should be false
    int subset_ac = bv_is_subset(&a, &c);  // a ⊆ c should be false
    
    printf("  a ⊆ b: %s (expected true)\n", subset_ab ? "true" : "false");
    printf("  b ⊆ a: %s (expected false)\n", subset_ba ? "true" : "false");
    printf("  a ⊆ c: %s (expected false)\n", subset_ac ? "true" : "false");
    
    int subset_ok = subset_ab && !subset_ba && !subset_ac;
    all_passed &= subset_ok;
    printf("  Subset operations correct: %s\n", subset_ok ? "✓" : "✗");
    
    // Test disjoint operation
    int disjoint_ab = bv_is_disjoint(&a, &b);  // a ∩ b ≠ ∅ should be false
    int disjoint_ac = bv_is_disjoint(&a, &c);  // a ∩ c = ∅ should be true
    int disjoint_bc = bv_is_disjoint(&b, &c);  // b ∩ c ≠ ∅ should be false
    
    printf("  a disjoint b: %s (expected false)\n", disjoint_ab ? "true" : "false");
    printf("  a disjoint c: %s (expected true)\n", disjoint_ac ? "true" : "false");
    printf("  b disjoint c: %s (expected true)\n", disjoint_bc ? "true" : "false");
    
    int disjoint_ok = !disjoint_ab && disjoint_ac && disjoint_bc;
    all_passed &= disjoint_ok;
    printf("  Disjoint operations correct: %s\n", disjoint_ok ? "✓" : "✗");
    
    bv_free(&a);
    bv_free(&b);
    bv_free(&c);
    print_test_result("Comparison Operations", all_passed);
}

// Test edge cases and large BitVecs
void test_edge_cases(void) {
    printf("\n=== Testing Edge Cases ===\n");
    
    int all_passed = 1;
    
    // Test large BitVec (crossing word boundary)
    BitVec large = bv_make(100);
    bv_set(&large, 0);
    bv_set(&large, 63);
    bv_set(&large, 64);
    bv_set(&large, 99);
    
    printf("  Large BitVec (100 bits) with bits 0, 63, 64, 99 set:\n  ");
    bv_print_bits(&large);
    
    int large_ok = bv_get(&large, 0) && bv_get(&large, 63) && 
                   bv_get(&large, 64) && bv_get(&large, 99) &&
                   !bv_get(&large, 1) && !bv_get(&large, 62) && 
                   !bv_get(&large, 65) && !bv_get(&large, 98);
    all_passed &= large_ok;
    printf("  Large BitVec operations correct: %s\n", large_ok ? "✓" : "✗");
    
    bv_free(&large);
    
    // Test print function with null BitVec
    printf("  Printing null BitVec: ");
    BitVec null_bv = {0, 0, NULL};
    bv_print_bits(&null_bv);
    printf("  (should show null message above)\n");
    
    print_test_result("Edge Cases", all_passed);
}

int main(void) {
    printf("=== SYSTEMATIC BITVEC TESTING ===\n");
    printf("Testing all functions in bitvec.c\n");
    
    test_bv_words_for();
    test_bv_creation();
    test_basic_operations();
    test_logical_operations();
    test_comparison_operations();
    test_edge_cases();
    
    printf("\n=== TESTING COMPLETE ===\n");
    printf("All BitVec functions have been systematically tested.\n");
    
    return 0;
}