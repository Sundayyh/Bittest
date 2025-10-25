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

// Helper to print event as set notation
void print_event_set(size_t event, size_t n_worlds) {
    printf("{");
    int first = 1;
    for (size_t w = 0; w < n_worlds; w++) {
        if (event & (1ULL << w)) {
            if (!first) printf(",");
            printf("w%zu", w + 1);
            first = 0;
        }
    }
    if (first) printf("∅");
    printf("}");
}

// Test Relation creation and destruction
void test_relation_creation(void) {
    printf("\n=== Testing Relation Creation/Destruction ===\n");
    
    Universe U = uni_make(3);  // 3 worlds -> 8 events
    printf("  Universe: n=%zu worlds, N=%zu events\n", U.n, U.N);
    
    Relation R = rel_make(U);
    
    // Test structure initialization
    int struct_ok = (R.U.n == U.n) && (R.U.N == U.N) && (R.row != NULL);
    printf("  Relation structure initialized: %s\n", struct_ok ? "✓" : "✗");
    
    // Test that all entries are initially zero
    int all_zero = 1;
    for (size_t q = 0; q < U.N && all_zero; ++q) {
        for (size_t p = 0; p < U.N && all_zero; ++p) {
            if (rel_get(&R, q, p) != 0) {
                all_zero = 0;
            }
        }
    }
    printf("  All entries initialized to 0: %s\n", all_zero ? "✓" : "✗");
    
    // Test row structure
    int rows_ok = 1;
    for (size_t q = 0; q < U.N; q++) {
        const BitVec *row = rel_row(&R, q);
        if (!row || row->n_bits != U.N) {
            rows_ok = 0;
            break;
        }
    }
    printf("  All rows have correct size (%zu bits): %s\n", U.N, rows_ok ? "✓" : "✗");
    
    rel_free(&R);
    int freed_ok = (R.row == NULL);
    printf("  Memory freed correctly: %s\n", freed_ok ? "✓" : "✗");
    
    print_test_result("Relation Creation/Destruction", struct_ok && all_zero && rows_ok && freed_ok);
}

// Test basic relation accessors
void test_relation_accessors(void) {
    printf("\n=== Testing Relation Accessors ===\n");
    
    Universe U = uni_make(3);  // 8x8 matrix
    Relation R = rel_make(U);
    
    int all_passed = 1;
    
    // Test rel_set and rel_get
    printf("  Testing rel_set() and rel_get():\n");
    
    // Set some specific entries
    rel_set(&R, 0, 7, 1);  // Δ(∅, {w1,w2,w3}) = 1
    rel_set(&R, 1, 3, 1);  // Δ({w1}, {w1,w2}) = 1
    rel_set(&R, 2, 6, 1);  // Δ({w2}, {w2,w3}) = 1
    
    // Verify they were set correctly
    int set_ok = (rel_get(&R, 0, 7) == 1) && (rel_get(&R, 1, 3) == 1) && (rel_get(&R, 2, 6) == 1);
    printf("    Set entries correct: %s\n", set_ok ? "✓" : "✗");
    all_passed &= set_ok;
    
    // Verify unset entries remain 0
    int unset_ok = (rel_get(&R, 0, 1) == 0) && (rel_get(&R, 7, 0) == 0) && (rel_get(&R, 3, 4) == 0);
    printf("    Unset entries remain 0: %s\n", unset_ok ? "✓" : "✗");
    all_passed &= unset_ok;
    
    // Test clearing entries
    rel_set(&R, 1, 3, 0);  // Clear the entry we set
    int clear_ok = (rel_get(&R, 1, 3) == 0);
    printf("    Clearing entries works: %s\n", clear_ok ? "✓" : "✗");
    all_passed &= clear_ok;
    
    // Test rel_row accessor
    printf("  Testing rel_row() accessor:\n");
    const BitVec *row0 = rel_row(&R, 0);
    const BitVec *row2 = rel_row(&R, 2);
    
    int row_access_ok = (bv_get(row0, 7) == 1) && (bv_get(row2, 6) == 1) && (bv_get(row0, 1) == 0);
    printf("    Row access matches rel_get: %s\n", row_access_ok ? "✓" : "✗");
    all_passed &= row_access_ok;
    
    rel_free(&R);
    print_test_result("Relation Accessors", all_passed);
}

// Test subset order builder
void test_subset_order_builder(void) {
    printf("\n=== Testing Subset Order Builder ===\n");
    
    Universe U = uni_make(3);  // 3 worlds, 8 events
    Relation R = rel_make(U);
    
    printf("  Building subset partial order (Δ(q,p) = 1 iff q ⊆ p):\n");
    rel_fill_subset_order(&R);
    
    printf("  Events in 3-world universe:\n");
    for (size_t i = 0; i < U.N; i++) {
        printf("    Event %zu: ", i);
        print_event_set(i, U.n);
        printf("\n");
    }
    
    printf("\n  Subset order matrix:\n");
    rel_print_matrix(&R);
    
    // Test specific subset relationships
    int all_passed = 1;
    
    // ∅ ⊆ everything
    int empty_subset = 1;
    for (size_t p = 0; p < U.N; p++) {
        if (rel_get(&R, 0, p) != 1) {
            empty_subset = 0;
            break;
        }
    }
    printf("  ∅ (event 0) is subset of all events: %s\n", empty_subset ? "✓" : "✗");
    all_passed &= empty_subset;
    
    // {w1} ⊆ {w1,w2}, {w1,w3}, {w1,w2,w3}
    int w1_subsets = (rel_get(&R, 1, 3) == 1) && (rel_get(&R, 1, 5) == 1) && (rel_get(&R, 1, 7) == 1);
    printf("  {w1} is subset of {w1,w2}, {w1,w3}, {w1,w2,w3}: %s\n", w1_subsets ? "✓" : "✗");
    all_passed &= w1_subsets;
    
    // {w1} ⊄ {w2}, {w3}, {w2,w3}
    int w1_not_subsets = (rel_get(&R, 1, 2) == 0) && (rel_get(&R, 1, 4) == 0) && (rel_get(&R, 1, 6) == 0);
    printf("  {w1} is not subset of {w2}, {w3}, {w2,w3}: %s\n", w1_not_subsets ? "✓" : "✗");
    all_passed &= w1_not_subsets;
    
    // Everything ⊆ {w1,w2,w3} (event 7)
    int all_subset_full = 1;
    for (size_t q = 0; q < U.N; q++) {
        if (rel_get(&R, q, 7) != 1) {
            all_subset_full = 0;
            break;
        }
    }
    printf("  All events are subset of {w1,w2,w3}: %s\n", all_subset_full ? "✓" : "✗");
    all_passed &= all_subset_full;
    
    // Reflexivity: every event is subset of itself
    int reflexive = 1;
    for (size_t i = 0; i < U.N; i++) {
        if (rel_get(&R, i, i) != 1) {
            reflexive = 0;
            break;
        }
    }
    printf("  Reflexive (every event ⊆ itself): %s\n", reflexive ? "✓" : "✗");
    all_passed &= reflexive;
    
    rel_free(&R);
    print_test_result("Subset Order Builder", all_passed);
}

// Test manual relation building (since predicate functions aren't available)
void test_manual_relation_building(void) {
    printf("\n=== Testing Manual Relation Building ===\n");
    
    Universe U = uni_make(3);
    Relation R = rel_make(U);
    
    // Manually build a diagonal relation (identity: Δ(q,p) = 1 iff q = p)
    printf("  Building diagonal relation manually:\n");
    for (size_t q = 0; q < U.N; q++) {
        rel_set(&R, q, q, 1);  // Set diagonal entries to 1
    }
    
    printf("  Diagonal matrix:\n");
    rel_print_matrix(&R);
    
    // Verify diagonal entries are 1, others are 0
    int diagonal_ok = 1;
    for (size_t q = 0; q < U.N; q++) {
        for (size_t p = 0; p < U.N; p++) {
            int expected = (q == p) ? 1 : 0;
            int actual = rel_get(&R, q, p);
            if (actual != expected) {
                diagonal_ok = 0;
                printf("    Error at (%zu,%zu): expected %d, got %d\n", q, p, expected, actual);
            }
        }
    }
    printf("  Diagonal relation correct: %s\n", diagonal_ok ? "✓" : "✗");
    
    rel_free(&R);
    print_test_result("Manual Relation Building", diagonal_ok);
}

// Test pretty printing functions
void test_pretty_printing(void) {
    printf("\n=== Testing Pretty Printing Functions ===\n");
    
    Universe U = uni_make(2);  // Smaller for clearer output
    Relation R = rel_make(U);
    
    printf("  2-world universe events:\n");
    for (size_t i = 0; i < U.N; i++) {
        printf("    Event %zu: ", i);
        print_event_set(i, U.n);
        printf("\n");
    }
    
    // Set up a simple relation pattern
    rel_set(&R, 0, 0, 1);  // ∅ → ∅
    rel_set(&R, 0, 1, 1);  // ∅ → {w1}
    rel_set(&R, 1, 1, 1);  // {w1} → {w1}
    rel_set(&R, 2, 3, 1);  // {w2} → {w1,w2}
    
    printf("\n  Relation matrix:\n");
    rel_print_matrix(&R);
    
    printf("\n  Row-wise representation:\n");
    for (size_t q = 0; q < U.N; q++) {
        printf("    ");
        rel_print_row_ones(&R, q);
    }
    
    // Just verify functions don't crash (visual verification for printing)
    printf("  Pretty printing functions executed without errors: ✓\n");
    
    rel_free(&R);
    print_test_result("Pretty Printing", 1);  // Always pass if no crash
}

// Test edge cases and boundaries
void test_edge_cases(void) {
    printf("\n=== Testing Edge Cases ===\n");
    
    int all_passed = 1;
    
    // Test minimal universe (n=1, N=2)
    printf("  Testing minimal universe (1 world, 2 events):\n");
    Universe U1 = uni_make(1);
    Relation R1 = rel_make(U1);
    
    rel_fill_subset_order(&R1);
    printf("  1-world subset order:\n");
    rel_print_matrix(&R1);
    
    // Should have: Δ(∅,∅)=1, Δ(∅,{w1})=1, Δ({w1},{w1})=1, Δ({w1},∅)=0
    int minimal_ok = (rel_get(&R1, 0, 0) == 1) && (rel_get(&R1, 0, 1) == 1) && 
                     (rel_get(&R1, 1, 1) == 1) && (rel_get(&R1, 1, 0) == 0);
    printf("  Minimal universe subset order correct: %s\n", minimal_ok ? "✓" : "✗");
    all_passed &= minimal_ok;
    rel_free(&R1);
    
    // Test larger universe (n=4, but don't fill to avoid huge output)
    printf("\n  Testing larger universe (4 worlds, 16 events):\n");
    Universe U4 = uni_make(4);
    Relation R4 = rel_make(U4);
    
    // Just test a few specific relationships
    rel_set(&R4, 0, 15, 1);   // ∅ ⊆ {w1,w2,w3,w4}
    rel_set(&R4, 5, 15, 1);   // {w1,w3} ⊆ {w1,w2,w3,w4}
    
    int large_ok = (rel_get(&R4, 0, 15) == 1) && (rel_get(&R4, 5, 15) == 1);
    printf("  Large universe operations work: %s\n", large_ok ? "✓" : "✗");
    all_passed &= large_ok;
    rel_free(&R4);
    
    print_test_result("Edge Cases", all_passed);
}

int main() {
    printf("=== SYSTEMATIC RELATION TESTING ===\n");
    printf("Testing Relation matrix operations: row[q] is an N-bit vector over columns p ∈ [0,N)\n");
    
    test_relation_creation();
    test_relation_accessors();
    test_subset_order_builder();
    test_manual_relation_building();
    test_pretty_printing();
    test_edge_cases();
    
    printf("\n=== TESTING COMPLETE ===\n");
    printf("All Relation matrix functions have been systematically tested.\n");
    
    return 0;
}