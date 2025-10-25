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

// Helper to print binary representation of uint64_t
void print_event_bits(uint64_t event, size_t n_bits) {
    printf("0b");
    for (int i = n_bits - 1; i >= 0; i--) {
        printf("%d", (int)((event >> i) & 1));
        if (i % 4 == 0 && i > 0) printf(" ");
    }
}

// Test pow2_size_t utility function
void test_pow2_size_t(void) {
    printf("\n=== Testing pow2_size_t() ===\n");
    
    struct {
        size_t input;
        size_t expected;
    } test_cases[] = {
        {0, 1},     // 2^0 = 1
        {1, 2},     // 2^1 = 2
        {2, 4},     // 2^2 = 4
        {3, 8},     // 2^3 = 8
        {4, 16},    // 2^4 = 16
        {10, 1024}, // 2^10 = 1024
    };
    
    int all_passed = 1;
    for (size_t i = 0; i < sizeof(test_cases)/sizeof(test_cases[0]); i++) {
        size_t result = pow2_size_t(test_cases[i].input);
        int passed = (result == test_cases[i].expected);
        all_passed &= passed;
        printf("  pow2_size_t(%zu) = %zu (expected %zu) %s\n", 
               test_cases[i].input, result, test_cases[i].expected, 
               passed ? "✓" : "✗");
    }
    
    print_test_result("pow2_size_t", all_passed);
}

// Test Universe creation and properties
void test_universe(void) {
    printf("\n=== Testing Universe Creation ===\n");
    
    int all_passed = 1;
    
    // Test small universe (n=3, N=8)
    Universe U3 = uni_make(3);
    printf("  Universe with n=3: n=%zu, N=%zu\n", U3.n, U3.N);
    int u3_ok = (U3.n == 3) && (U3.N == 8);
    all_passed &= u3_ok;
    printf("  n=3 universe correct: %s\n", u3_ok ? "✓" : "✗");
    
    // Test medium universe (n=4, N=16)
    Universe U4 = uni_make(4);
    printf("  Universe with n=4: n=%zu, N=%zu\n", U4.n, U4.N);
    int u4_ok = (U4.n == 4) && (U4.N == 16);
    all_passed &= u4_ok;
    printf("  n=4 universe correct: %s\n", u4_ok ? "✓" : "✗");
    
    // Test relationship between n and N
    printf("  Verifying N = 2^n relationship:\n");
    for (size_t n = 1; n <= 6; n++) {
        Universe U = uni_make(n);
        size_t expected_N = 1ULL << n;
        int correct = (U.N == expected_N);
        all_passed &= correct;
        printf("    n=%zu → N=%zu (expected %zu) %s\n", 
               n, U.N, expected_N, correct ? "✓" : "✗");
    }
    
    print_test_result("Universe Creation", all_passed);
}

// Test event encoding and operations
void test_event_operations(void) {
    printf("\n=== Testing Event Operations ===\n");
    
    // Use 4-bit events for easy visualization
    size_t n = 4;
    printf("  Testing with %zu-bit events (N=16 possible events)\n", n);
    
    // Test basic event operations with clear bit patterns
    uint64_t event_a = 0b1010;  // {w2, w4} = events 1 and 3
    uint64_t event_b = 0b1100;  // {w3, w4} = events 2 and 3
    uint64_t event_c = 0b0011;  // {w1, w2} = events 0 and 1
    
    printf("  event_a = "); print_event_bits(event_a, n); printf(" (worlds {1,3})\n");
    printf("  event_b = "); print_event_bits(event_b, n); printf(" (worlds {2,3})\n");
    printf("  event_c = "); print_event_bits(event_c, n); printf(" (worlds {0,1})\n");
    
    int all_passed = 1;
    
    // Test event_and (intersection)
    uint64_t and_result = event_and(event_a, event_b);
    printf("  event_a ∩ event_b = "); print_event_bits(and_result, n); printf(" (expected world {3})\n");
    int and_ok = (and_result == 0b1000);  // Only world 3 common
    all_passed &= and_ok;
    printf("  AND operation correct: %s\n", and_ok ? "✓" : "✗");
    
    // Test event_or (union)
    uint64_t or_result = event_or(event_a, event_b);
    printf("  event_a ∪ event_b = "); print_event_bits(or_result, n); printf(" (expected worlds {1,2,3})\n");
    int or_ok = (or_result == 0b1110);  // Worlds 1, 2, 3
    all_passed &= or_ok;
    printf("  OR operation correct: %s\n", or_ok ? "✓" : "✗");
    
    // Test event_not (complement)
    uint64_t not_result = event_not(event_a, n);
    printf("  ¬event_a = "); print_event_bits(not_result, n); printf(" (expected worlds {0,2})\n");
    int not_ok = (not_result == 0b0101);  // Complement of {1,3} is {0,2}
    all_passed &= not_ok;
    printf("  NOT operation correct: %s\n", not_ok ? "✓" : "✗");
    
    // Test event_subset
    int subset_ab = event_subset(event_a, event_b);  // {1,3} ⊆ {2,3} ? NO
    int subset_intersect = event_subset(and_result, event_a);  // {3} ⊆ {1,3} ? YES
    printf("  event_a ⊆ event_b: %s (expected false)\n", subset_ab ? "true" : "false");
    printf("  (a∩b) ⊆ event_a: %s (expected true)\n", subset_intersect ? "true" : "false");
    int subset_ok = !subset_ab && subset_intersect;
    all_passed &= subset_ok;
    printf("  Subset operations correct: %s\n", subset_ok ? "✓" : "✗");
    
    // Test event_disjoint
    int disjoint_ac = event_disjoint(event_a, event_c);  // {1,3} ∩ {0,1} = {1} ≠ ∅
    int disjoint_ab = event_disjoint(event_a, event_b);  // {1,3} ∩ {2,3} = {3} ≠ ∅
    uint64_t event_d = 0b0100;  // {w3} = world 2 only
    int disjoint_ad = event_disjoint(event_a, event_d);  // {1,3} ∩ {2} = ∅
    printf("  event_a disjoint event_c: %s (expected false - share world 1)\n", disjoint_ac ? "true" : "false");
    printf("  event_a disjoint event_b: %s (expected false - share world 3)\n", disjoint_ab ? "true" : "false");
    printf("  event_a disjoint {2}: %s (expected true - no shared worlds)\n", disjoint_ad ? "true" : "false");
    int disjoint_ok = !disjoint_ac && !disjoint_ab && disjoint_ad;
    all_passed &= disjoint_ok;
    printf("  Disjoint operations correct: %s\n", disjoint_ok ? "✓" : "✗");
    
    print_test_result("Event Operations", all_passed);
}

// Test event encoding interpretation
void test_event_encoding(void) {
    printf("\n=== Testing Event Encoding Interpretation ===\n");
    
    size_t n = 3;  // 3 worlds: w1, w2, w3
    Universe U = uni_make(n);
    
    printf("  Universe: %zu worlds {w1, w2, w3}, %zu events total\n", U.n, U.N);
    printf("  Event encoding: LSB = w1, MSB = w3\n\n");
    
    // Show all possible events in a 3-world universe
    printf("  All possible events in this universe:\n");
    for (size_t k = 0; k < U.N; k++) {
        printf("    Event %zu: ", k);
        print_event_bits(k, n);
        printf(" = {");
        
        int first = 1;
        for (size_t world = 0; world < n; world++) {
            if (k & (1ULL << world)) {
                if (!first) printf(", ");
                printf("w%zu", world + 1);
                first = 0;
            }
        }
        if (first) printf("∅");  // Empty set
        printf("}\n");
    }
    
    // Test specific event interpretations
    printf("\n  Testing specific event interpretations:\n");
    int all_passed = 1;
    
    // Event 0: empty set
    uint64_t empty = 0;
    int empty_ok = 1;
    for (size_t w = 0; w < n; w++) {
        if (empty & (1ULL << w)) empty_ok = 0;
    }
    printf("    Event 0 is empty set: %s\n", empty_ok ? "✓" : "✗");
    all_passed &= empty_ok;
    
    // Event 7 (0b111): full set {w1, w2, w3}
    uint64_t full = 7;
    int full_ok = 1;
    for (size_t w = 0; w < n; w++) {
        if (!(full & (1ULL << w))) full_ok = 0;
    }
    printf("    Event 7 is full set: %s\n", full_ok ? "✓" : "✗");
    all_passed &= full_ok;
    
    // Event 5 (0b101): {w1, w3}
    uint64_t event_13 = 5;
    int e13_ok = (event_13 & 1) && !(event_13 & 2) && (event_13 & 4);
    printf("    Event 5 is {w1, w3}: %s\n", e13_ok ? "✓" : "✗");
    all_passed &= e13_ok;
    
    print_test_result("Event Encoding Interpretation", all_passed);
}

// Test edge cases and boundary conditions
void test_edge_cases(void) {
    printf("\n=== Testing Edge Cases ===\n");
    
    int all_passed = 1;
    
    // Test single world universe
    Universe U1 = uni_make(1);
    printf("  Single world universe: n=%zu, N=%zu\n", U1.n, U1.N);
    int u1_ok = (U1.n == 1) && (U1.N == 2);
    all_passed &= u1_ok;
    printf("  Single world correct: %s (should have 2 events: ∅ and {w1})\n", u1_ok ? "✓" : "✗");
    
    // Test event operations on single-bit events
    uint64_t e0 = 0;  // ∅
    uint64_t e1 = 1;  // {w1}
    
    int single_and = event_and(e0, e1) == 0;
    int single_or = event_or(e0, e1) == 1;
    int single_not = event_not(e0, 1) == 1;
    int single_ops = single_and && single_or && single_not;
    all_passed &= single_ops;
    printf("  Single-world operations: %s\n", single_ops ? "✓" : "✗");
    
    // Test larger universe
    Universe U6 = uni_make(6);
    printf("  6-world universe: n=%zu, N=%zu (2^6 = 64)\n", U6.n, U6.N);
    int u6_ok = (U6.n == 6) && (U6.N == 64);
    all_passed &= u6_ok;
    printf("  6-world universe correct: %s\n", u6_ok ? "✓" : "✗");
    
    print_test_result("Edge Cases", all_passed);
}

int main() {
    printf("=== SYSTEMATIC UNIVERSE AND EVENT TESTING ===\n");
    printf("Testing Universe creation and event encoding from relation.c\n");
    
    test_pow2_size_t();
    test_universe();
    test_event_operations();
    test_event_encoding();
    test_edge_cases();
    
    printf("\n=== TESTING COMPLETE ===\n");
    printf("All Universe and event encoding functions have been systematically tested.\n");
    
    return 0;
}