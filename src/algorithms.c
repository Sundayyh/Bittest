#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "bitvec.h"
#include "relation.h"
#include "partition.h"

/* =============== Hash Table for Relation Deduplication =============== */

#define HASH_TABLE_SIZE 50000  // Prime number for better distribution

typedef struct RelationNode {
    Relation rel;
    struct RelationNode *next;
} RelationNode;

typedef struct {
    RelationNode *buckets[HASH_TABLE_SIZE];
    size_t count;
} RelationHashTable;

/* Simple hash function for relations - XOR of all relation bits */
static uint64_t hash_relation(const Relation *R) {
    uint64_t hash = 0;
    size_t N = R->U.N;
    
    for (size_t q = 0; q < N; q++) {
        const BitVec *row = &R->row[q];
        for (size_t w = 0; w < row->n_words; w++) {
            hash ^= row->w[w];
            hash = (hash << 1) | (hash >> 63); // Rotate left by 1
        }
    }
    
    return hash;
}

/* Initialize hash table */
static RelationHashTable* hash_table_create(void) {
    RelationHashTable *table = calloc(1, sizeof(RelationHashTable));
    assert(table);
    return table;
}

/* Free hash table and all stored relations */
static void hash_table_free(RelationHashTable *table) {
    if (!table) return;
    
    for (size_t i = 0; i < HASH_TABLE_SIZE; i++) {
        RelationNode *node = table->buckets[i];
        while (node) {
            RelationNode *next = node->next;
            rel_free(&node->rel);
            free(node);
            node = next;
        }
    }
    free(table);
}

/* Check if two relations are equal */
static bool relations_equal(const Relation *R1, const Relation *R2) {
    if (R1->U.N != R2->U.N) return false;
    
    size_t N = R1->U.N;
    for (size_t q = 0; q < N; q++) {
        const BitVec *row1 = &R1->row[q];
        const BitVec *row2 = &R2->row[q];
        
        for (size_t w = 0; w < row1->n_words; w++) {
            if (row1->w[w] != row2->w[w]) return false;
        }
    }
    return true;
}

/* Insert relation into hash table if not already present */
static bool hash_table_insert(RelationHashTable *table, const Relation *R) {
    uint64_t hash = hash_relation(R);
    size_t bucket = hash % HASH_TABLE_SIZE;
    
    // Check if relation already exists
    RelationNode *node = table->buckets[bucket];
    while (node) {
        if (relations_equal(&node->rel, R)) {
            return false; // Duplicate found
        }
        node = node->next;
    }
    
    // Create new node and copy relation
    node = malloc(sizeof(RelationNode));
    assert(node);
    
    node->rel = rel_make(R->U);
    // Deep copy the relation
    for (size_t q = 0; q < R->U.N; q++) {
        for (size_t p = 0; p < R->U.N; p++) {
            if (rel_get(R, q, p)) {
                rel_set(&node->rel, q, p, 1);
            }
        }
    }
    
    // Insert at head of bucket
    node->next = table->buckets[bucket];
    table->buckets[bucket] = node;
    table->count++;
    
    return true; // Successfully inserted
}

/* =============== Closure Algorithms =============== */

/* Copy relation R_src to R_dst */
static void relation_copy(Relation *R_dst, const Relation *R_src) {
    assert(R_dst->U.N == R_src->U.N);
    
    for (size_t q = 0; q < R_src->U.N; q++) {
        bv_clear(&R_dst->row[q]);
        for (size_t p = 0; p < R_src->U.N; p++) {
            if (rel_get(R_src, q, p)) {
                rel_set(R_dst, q, p, 1);
            }
        }
    }
}

/* Compute transitive closure of relation R */
static void compute_transitive_closure(Relation *R) {
    size_t N = R->U.N;
    bool changed = true;
    
    // Floyd-Warshall algorithm for transitive closure
    while (changed) {
        changed = false;
        
        for (size_t k = 0; k < N; k++) {
            for (size_t i = 0; i < N; i++) {
                if (rel_get(R, i, k)) {
                    for (size_t j = 0; j < N; j++) {
                        if (rel_get(R, k, j) && !rel_get(R, i, j)) {
                            rel_set(R, i, j, 1);
                            changed = true;
                        }
                    }
                }
            }
        }
    }
}

/* Check if events are disjoint */
static bool events_disjoint(uint64_t a, uint64_t c) {
    return (a & c) == 0;
}

/* Compute disjoint-union closure: if a∩c=∅, b∩d=∅, a⪯b, c⪯d, then a∪c ⪯ b∪d */
static void compute_disjoint_union_closure(Relation *R) {
    size_t N = R->U.N;
    bool changed = true;
    
    while (changed) {
        changed = false;
        
        for (size_t a = 0; a < N; a++) {
            for (size_t b = 0; b < N; b++) {
                if (!rel_get(R, a, b)) continue;
                
                for (size_t c = 0; c < N; c++) {
                    for (size_t d = 0; d < N; d++) {
                        if (!rel_get(R, c, d)) continue;
                        
                        // Check disjointness conditions
                        if (events_disjoint(a, c) && events_disjoint(b, d)) {
                            size_t ac_union = a | c;  // a ∪ c
                            size_t bd_union = b | d;  // b ∪ d
                            
                            if (ac_union < N && bd_union < N && !rel_get(R, ac_union, bd_union)) {
                                rel_set(R, ac_union, bd_union, 1);
                                changed = true;
                            }
                        }
                    }
                }
            }
        }
    }
}

/* Check if relation satisfies all credence relation axioms */
static bool check_credence_axioms(const Relation *R) {
    size_t N = R->U.N;
    size_t n = R->U.n;
    
    // Axiom 1: Transitivity (should already be satisfied by closure)
    for (size_t i = 0; i < N; i++) {
        for (size_t j = 0; j < N; j++) {
            if (rel_get(R, i, j)) {
                for (size_t k = 0; k < N; k++) {
                    if (rel_get(R, j, k) && !rel_get(R, i, k)) {
                        return false; // Transitivity violated
                    }
                }
            }
        }
    }
    
    // Axiom 2: Non-triviality: Ω ⊀ ∅
    size_t omega = (1ULL << n) - 1; // Full universe
    size_t empty = 0;               // Empty set
    if (rel_get(R, omega, empty)) {
        return false; // Non-triviality violated
    }
    
    // Axiom 3: Monotonicity: if p ⊆ q then p ⪯ q (should already be satisfied by base)
    for (size_t p = 0; p < N; p++) {
        for (size_t q = 0; q < N; q++) {
            if (event_subset(p, q) && !rel_get(R, p, q)) {
                return false; // Monotonicity violated
            }
        }
    }
    
    // Axiom 4: Disjoint-union (should already be satisfied by closure)
    for (size_t a = 0; a < N; a++) {
        for (size_t b = 0; b < N; b++) {
            if (!rel_get(R, a, b)) continue;
            
            for (size_t c = 0; c < N; c++) {
                for (size_t d = 0; d < N; d++) {
                    if (!rel_get(R, c, d)) continue;
                    
                    if (events_disjoint(a, c) && events_disjoint(b, d)) {
                        size_t ac_union = a | c;
                        size_t bd_union = b | d;
                        
                        if (ac_union < N && bd_union < N && !rel_get(R, ac_union, bd_union)) {
                            return false; // Disjoint-union violated
                        }
                    }
                }
            }
        }
    }
    
    return true;
}

/* =============== Direct Axiom Checking Functions =============== */

/* Fast check for non-triviality: Ω ⊀ ∅ */
static inline bool check_non_triviality_fast(const Relation *R) {
    size_t omega = (1ULL << R->U.n) - 1; // Full universe
    size_t empty = 0;                     // Empty set
    return !rel_get(R, omega, empty);     // Should be false for valid relation
}

/* Fast check for transitivity without closure computation */
static bool check_transitivity_direct(const Relation *R) {
    size_t N = R->U.N;
    
    for (size_t i = 0; i < N; i++) {
        for (size_t j = 0; j < N; j++) {
            if (rel_get(R, i, j)) {
                for (size_t k = 0; k < N; k++) {
                    if (rel_get(R, j, k) && !rel_get(R, i, k)) {
                        return false; // Transitivity violated: i⪯j⪯k but i⊀k
                    }
                }
            }
        }
    }
    return true;
}

/* Fast check for disjoint-union axiom without closure computation */
static bool check_disjoint_union_direct(const Relation *R) {
    size_t N = R->U.N;
    
    for (size_t a = 0; a < N; a++) {
        for (size_t b = 0; b < N; b++) {
            if (!rel_get(R, a, b)) continue;
            
            for (size_t c = 0; c < N; c++) {
                for (size_t d = 0; d < N; d++) {
                    if (!rel_get(R, c, d)) continue;
                    
                    // Check disjointness: a∩c=∅ and b∩d=∅
                    if (events_disjoint(a, c) && events_disjoint(b, d)) {
                        size_t ac_union = a | c;  // a ∪ c
                        size_t bd_union = b | d;  // b ∪ d
                        
                        if (ac_union < N && bd_union < N && !rel_get(R, ac_union, bd_union)) {
                            return false; // Disjoint-union violated: a⪯b∧c⪯d∧a⊥c∧b⊥d but a∪c⊀b∪d
                        }
                    }
                }
            }
        }
    }
    return true;
}

/* Fast check for monotonicity (should always be satisfied by base relation) */
static bool check_monotonicity_fast(const Relation *R) {
    size_t N = R->U.N;
    
    for (size_t p = 0; p < N; p++) {
        for (size_t q = 0; q < N; q++) {
            if (event_subset(p, q) && !rel_get(R, p, q)) {
                return false; // Monotonicity violated: p⊆q but p⊀q
            }
        }
    }
    return true;
}

/* =============== Original Closure-Based Algorithm =============== */

/* Generate all valid credence relations using closure computation */
size_t generate_credence_relations_closure(Universe U, size_t max_relations, Relation **output_relations) {
    assert(output_relations);
    
    printf("Starting CLOSURE-BASED credence relation search for %zu-world universe (N=%zu events)\n", U.n, U.N);
    printf("Algorithm: Closure computation (original implementation)\n");
    printf("Maximum relations to store: %zu\n", max_relations);
    
    // Initialize hash table for deduplication
    RelationHashTable *hash_table = hash_table_create();
    
    // Create base subset order relation
    Relation base_rel = rel_make(U);
    rel_fill_subset_order(&base_rel);
    
    // Allocate output array
    *output_relations = malloc(max_relations * sizeof(Relation));
    assert(*output_relations);
    
    size_t found_count = 0;
    size_t total_checked = 0;
    
    // Calculate total number of 0-bits in base relation to iterate through
    size_t total_zeros = 0;
    for (size_t q = 0; q < U.N; q++) {
        for (size_t p = 0; p < U.N; p++) {
            if (!rel_get(&base_rel, q, p)) {
                total_zeros++;
            }
        }
    }
    
    printf("Base relation has %zu zero bits to potentially flip\n", total_zeros);
    printf("Algorithm: Generate relation → Compute closures → Check axioms\n");
    
    // Create array of all zero-bit positions
    typedef struct { size_t q, p; } BitPos;
    BitPos *zero_positions = malloc(total_zeros * sizeof(BitPos));
    assert(zero_positions);
    
    size_t zero_idx = 0;
    for (size_t q = 0; q < U.N; q++) {
        for (size_t p = 0; p < U.N; p++) {
            if (!rel_get(&base_rel, q, p)) {
                zero_positions[zero_idx].q = q;
                zero_positions[zero_idx].p = p;
                zero_idx++;
            }
        }
    }
    
    // Limit search space for closure-based algorithm (much slower)
    uint64_t max_subset = (1ULL << total_zeros) - 1;
    size_t search_limit = total_zeros;
    
    // For closure algorithm, use smaller search space due to computational cost
    if (total_zeros > 22) {
        printf("Warning: Too many zero positions (%zu) for closure algorithm, limiting to first 22\n", total_zeros);
        search_limit = 22;
        max_subset = (1ULL << 22) - 1;
    }
    
    printf("Testing %llu combinations (2^%zu) with closure computation\n", 
           (unsigned long long)(max_subset + 1), search_limit);
    
    for (uint64_t subset = 0; subset <= max_subset && found_count < max_relations; subset++) {
        // Create working relation by copying base
        Relation work_rel = rel_make(U);
        relation_copy(&work_rel, &base_rel);
        
        // Flip the bits specified by current subset
        for (size_t bit = 0; bit < search_limit; bit++) {
            if (subset & (1ULL << bit)) {
                size_t q = zero_positions[bit].q;
                size_t p = zero_positions[bit].p;
                rel_set(&work_rel, q, p, 1);
            }
        }
        
        total_checked++;
        
        // Original closure-based approach
        
        // 1. Compute transitive closure
        compute_transitive_closure(&work_rel);
        
        // 2. Compute disjoint-union closure
        compute_disjoint_union_closure(&work_rel);
        
        // 3. Check if all axioms are satisfied
        if (check_credence_axioms(&work_rel)) {
            // Valid credence relation found!
            // Try to insert into hash table (deduplication)
            if (hash_table_insert(hash_table, &work_rel)) {
                // Successfully inserted (not a duplicate)
                (*output_relations)[found_count] = rel_make(U);  // Initialize destination relation
                relation_copy(&(*output_relations)[found_count], &work_rel);
                found_count++;
                
                if (found_count % 10 == 0) {
                    printf("Found %zu valid relations (checked %zu combinations)\n", 
                           found_count, total_checked);
                }
                
                // Stop early when we reach max_relations
                if (found_count >= max_relations) {
                    rel_free(&work_rel);
                    break;
                }
            }
        }
        
        rel_free(&work_rel);
        
        // Progress reporting (more frequent for slower algorithm)
        if (total_checked % 1000 == 0) {
            printf("Closure progress: checked %zu/%llu combinations, found %zu valid relations\n", 
                   total_checked, (unsigned long long)(max_subset + 1), found_count);
        }
    }
    
    printf("Closure search complete: found %zu unique valid credence relations\n", found_count);
    printf("Total combinations checked: %zu/%llu (%.2f%%)\n", 
           total_checked, (unsigned long long)(max_subset + 1), 
           100.0 * total_checked / (max_subset + 1));
    printf("Hash table efficiency: %zu relations stored, %d buckets used\n", 
           hash_table->count, HASH_TABLE_SIZE);
    
    // Cleanup
    free(zero_positions);
    rel_free(&base_rel);
    hash_table_free(hash_table);
    
    return found_count;
}

/* =============== Improved Direct Search Algorithm =============== */

/* Generate all valid credence relations by direct axiom checking */
size_t generate_credence_relations(Universe U, size_t max_relations, Relation **output_relations) {
    assert(output_relations);
    
    printf("Starting IMPROVED credence relation search for %zu-world universe (N=%zu events)\n", U.n, U.N);
    printf("Algorithm: Direct axiom checking (no closure computation)\n");
    printf("Maximum relations to store: %zu\n", max_relations);
    
    // Initialize hash table for deduplication
    RelationHashTable *hash_table = hash_table_create();
    
    // Create base subset order relation
    Relation base_rel = rel_make(U);
    rel_fill_subset_order(&base_rel);
    
    // Allocate output array
    *output_relations = malloc(max_relations * sizeof(Relation));
    assert(*output_relations);
    
    size_t found_count = 0;
    size_t total_checked = 0;
    size_t non_trivial_failed = 0;
    size_t monotonic_failed = 0;
    size_t transitive_failed = 0;
    size_t disjoint_union_failed = 0;
    
    // Calculate total number of 0-bits in base relation to iterate through
    size_t total_zeros = 0;
    for (size_t q = 0; q < U.N; q++) {
        for (size_t p = 0; p < U.N; p++) {
            if (!rel_get(&base_rel, q, p)) {
                total_zeros++;
            }
        }
    }
    
    printf("Base relation has %zu zero bits to potentially flip\n", total_zeros);
    printf("Axiom checking order: Non-triviality → Monotonicity → Transitivity → Disjoint-union\n");
    
    // Create array of all zero-bit positions
    typedef struct { size_t q, p; } BitPos;
    BitPos *zero_positions = malloc(total_zeros * sizeof(BitPos));
    assert(zero_positions);
    
    size_t zero_idx = 0;
    for (size_t q = 0; q < U.N; q++) {
        for (size_t p = 0; p < U.N; p++) {
            if (!rel_get(&base_rel, q, p)) {
                zero_positions[zero_idx].q = q;
                zero_positions[zero_idx].p = p;
                zero_idx++;
            }
        }
    }
    
    // Enumerate all possible combinations of flipping 0-bits
    // Use bit manipulation to generate all subsets of zero positions
    uint64_t max_subset = (1ULL << total_zeros) - 1;
    if (total_zeros > 63) {
        printf("Warning: Too many zero positions (%zu), limiting to first 63\n", total_zeros);
        max_subset = ~0ULL; // All 64 bits set
        total_zeros = 63;
    }
    
    printf("Testing %llu combinations (2^%zu)\n", (unsigned long long)(max_subset + 1), total_zeros);
    
    for (uint64_t subset = 0; subset <= max_subset && found_count < max_relations; subset++) {
        // Create working relation by copying base
        Relation work_rel = rel_make(U);
        relation_copy(&work_rel, &base_rel);
        
        // Flip the bits specified by current subset
        for (size_t bit = 0; bit < total_zeros; bit++) {
            if (subset & (1ULL << bit)) {
                size_t q = zero_positions[bit].q;
                size_t p = zero_positions[bit].p;
                rel_set(&work_rel, q, p, 1);
            }
        }
        
        total_checked++;
        
        // Direct axiom checking in order of computational cost (cheap to expensive)
        
        // 1. Non-triviality check (O(1) - very fast)
        if (!check_non_triviality_fast(&work_rel)) {
            non_trivial_failed++;
            rel_free(&work_rel);
            continue;
        }
        
        // 2. Monotonicity check (O(N²) - should always pass for base+flips)
        if (!check_monotonicity_fast(&work_rel)) {
            monotonic_failed++;
            rel_free(&work_rel);
            continue;
        }
        
        // 3. Transitivity check (O(N³) - medium cost)
        if (!check_transitivity_direct(&work_rel)) {
            transitive_failed++;
            rel_free(&work_rel);
            continue;
        }
        
        // 4. Disjoint-union check (O(N⁴) - most expensive)
        if (!check_disjoint_union_direct(&work_rel)) {
            disjoint_union_failed++;
            rel_free(&work_rel);
            continue;
        }
        
        // If we reach here, relation satisfies all axioms!
        // Try to insert into hash table (deduplication)
        if (hash_table_insert(hash_table, &work_rel)) {
            // Successfully inserted (not a duplicate)
            (*output_relations)[found_count] = rel_make(U);  // Initialize destination relation
            relation_copy(&(*output_relations)[found_count], &work_rel);
            found_count++;
            
            if (found_count % 10 == 0) {
                printf("Found %zu valid relations (checked %zu combinations)\n", 
                       found_count, total_checked);
            }
            
            // Stop early when we reach max_relations
            if (found_count >= max_relations) {
                rel_free(&work_rel);
                break;
            }
        }
        
        rel_free(&work_rel);
        
        // Progress reporting
        if (total_checked % 10000 == 0) {
            printf("Progress: checked %zu/%llu combinations, found %zu valid relations\n", 
                   total_checked, (unsigned long long)(max_subset + 1), found_count);
            printf("  Failures: Non-trivial=%zu, Monotonic=%zu, Transitive=%zu, Disjoint-union=%zu\n",
                   non_trivial_failed, monotonic_failed, transitive_failed, disjoint_union_failed);
        }
    }
    
    printf("Search complete: found %zu unique valid credence relations\n", found_count);
    printf("Total combinations checked: %zu/%llu (%.2f%%)\n", 
           total_checked, (unsigned long long)(max_subset + 1), 
           100.0 * total_checked / (max_subset + 1));
    printf("Hash table efficiency: %zu relations stored, %d buckets used\n", 
           hash_table->count, HASH_TABLE_SIZE);
    
    printf("\nAxiom failure statistics:\n");
    printf("- Non-triviality failures: %zu (%.1f%%)\n", 
           non_trivial_failed, 100.0 * non_trivial_failed / total_checked);
    printf("- Monotonicity failures: %zu (%.1f%%)\n", 
           monotonic_failed, 100.0 * monotonic_failed / total_checked);
    printf("- Transitivity failures: %zu (%.1f%%)\n", 
           transitive_failed, 100.0 * transitive_failed / total_checked);
    printf("- Disjoint-union failures: %zu (%.1f%%)\n", 
           disjoint_union_failed, 100.0 * disjoint_union_failed / total_checked);
    printf("- Valid relations: %zu (%.1f%%)\n", 
           hash_table->count, 100.0 * hash_table->count / total_checked);
    
    // Cleanup
    free(zero_positions);
    rel_free(&base_rel);
    hash_table_free(hash_table);
    
    return found_count;
}

/* Free array of relations */
void free_credence_relations(Relation *relations, size_t count) {
    if (!relations) return;
    
    for (size_t i = 0; i < count; i++) {
        rel_free(&relations[i]);
    }
    free(relations);
}

/* =============== Utility Functions for Analysis =============== */

/* Print summary statistics about a credence relation */
void print_relation_stats(const Relation *R, size_t index) {
    size_t N = R->U.N;
    size_t total_bits = N * N;
    size_t set_bits = 0;
    
    for (size_t q = 0; q < N; q++) {
        for (size_t p = 0; p < N; p++) {
            if (rel_get(R, q, p)) {
                set_bits++;
            }
        }
    }
    
    printf("Relation %zu: %zu/%zu bits set (%.1f%% density)\n", 
           index, set_bits, total_bits, 100.0 * set_bits / total_bits);
}

/* Print first few relations for inspection */
void print_sample_relations(const Relation *relations, size_t count, size_t sample_size) {
    size_t to_print = (count < sample_size) ? count : sample_size;
    
    printf("\nSample of first %zu relations:\n", to_print);
    for (size_t i = 0; i < to_print; i++) {
        print_relation_stats(&relations[i], i);
        
        // Print matrix for small universes
        if (relations[i].U.N <= 8) {
            printf("Matrix for relation %zu:\n", i);
            rel_print_matrix(&relations[i]);
            printf("\n");
        }
    }
}

/* =============== Common Knowledge and Agreeing to Disagree =============== */

/* 
 * Test for agreeing to disagree scenario.
 * 
 * Input: 
 *   - rel: admissible credence relation
 *   - I1, I2: distinct information partitions for agents 1 and 2
 *   - p, q: events to test agreement/disagreement on
 *   - U: universe
 * 
 * Output:
 *   - Returns the intersection K^∞[Δ₁(p,q)=1] ∩ K^∞[Δ₂(p,q)=0]
 *   - If empty (no agreeing to disagree), returns 0
 * 
 * Mathematical definition:
 *   K^∞[Δᵢ(p,q)=r] = largest event in K₁∩K₂ that is ⊆ [Δᵢ(p,q)=r]
 *   where [Δᵢ(p,q)=r] = {w∈Ω: Δ^w_i(p,q) = r}
 */
uint64_t test_agreeing_to_disagree(const Relation *rel, const Partition *I1, const Partition *I2,
                                  uint64_t p, uint64_t q, Universe U) {
    assert(rel && I1 && I2);
    assert(rel->U.N == U.N && rel->U.n == U.n);
    
    // Step 1: Compute [Δ₁(p,q)=1] and [Δ₂(p,q)=0] using determinant function
    uint64_t delta1_agree = compute_determinant_event((const struct Partition*)I1, rel, p, q, 1, U);     // Agent 1 agrees
    uint64_t delta2_disagree = compute_determinant_event((const struct Partition*)I2, rel, p, q, 0, U);  // Agent 2 disagrees
    
    // Step 2: Compute intersection of knowledge fields K₁ ∩ K₂  
    BitVec common_field = knowledge_field_intersection(I1, I2, U);
    
    // Step 3: Compute K^∞[Δ₁(p,q)=1] = largest event in K₁∩K₂ ⊆ [Δ₁(p,q)=1]
    uint64_t k_inf_delta1_agree = common_knowledge_operator(&common_field, delta1_agree, U);
    
    // Step 4: Compute K^∞[Δ₂(p,q)=0] = largest event in K₁∩K₂ ⊆ [Δ₂(p,q)=0]  
    uint64_t k_inf_delta2_disagree = common_knowledge_operator(&common_field, delta2_disagree, U);
    
    // Step 5: Compute final intersection K^∞[Δ₁(p,q)=1] ∩ K^∞[Δ₂(p,q)=0]
    uint64_t intersection = event_and(k_inf_delta1_agree, k_inf_delta2_disagree);
    
    // Cleanup
    bv_free(&common_field);
    
    return intersection;
}

/* 
 * Comprehensive search for agreeing to disagree examples
 * 
 * Input:
 *   - relations: array of valid credence relations to test
 *   - rel_count: number of relations
 *   - partitions: array of all partitions to test
 *   - part_count: number of partitions  
 *   - U: universe
 * 
 * Output:
 *   - Prints all found examples of agreeing to disagree
 *   - Returns total number of examples found
 */
size_t search_agreeing_to_disagree_examples(const Relation *relations, size_t rel_count,
                                           const Partition *partitions, size_t part_count,
                                           Universe U) {
    assert(relations && partitions);
    
    printf("\n=== SEARCHING FOR AGREEING TO DISAGREE EXAMPLES ===\n");
    printf("Testing %zu relations × %zu partition pairs × %zu event pairs\n", 
           rel_count, part_count * (part_count - 1), U.N * U.N);
    
    size_t examples_found = 0;
    size_t total_tests = 0;
    
    // Iterate through all relations
    for (size_t r = 0; r < rel_count; r++) {
        const Relation *rel = &relations[r];
        
        // Iterate through all distinct pairs of partitions
        for (size_t i1 = 0; i1 < part_count; i1++) {
            for (size_t i2 = i1 + 1; i2 < part_count; i2++) {  // i2 > i1 ensures distinct pairs
                const Partition *I1 = &partitions[i1];
                const Partition *I2 = &partitions[i2];
                
                // Iterate through all pairs of events p, q
                for (uint64_t p = 0; p < U.N; p++) {
                    for (uint64_t q = 0; q < U.N; q++) {
                        total_tests++;
                        
                        // Test for agreeing to disagree
                        uint64_t intersection = test_agreeing_to_disagree(rel, I1, I2, p, q, U);
                        
                        // If intersection is non-empty, we found an example!
                        if (intersection != 0) {
                            examples_found++;
                            
                            printf("\n*** EXAMPLE %zu FOUND ***\n", examples_found);
                            printf("Relation %zu, Partitions (%zu,%zu), Events p=%llu q=%llu\n", 
                                   r, i1, i2, (unsigned long long)p, (unsigned long long)q);
                            
                            printf("Partition I1: ");
                            part_print(I1, U);
                            printf("\nPartition I2: ");
                            part_print(I2, U);
                            printf("\n");
                            
                            printf("Events: p=");
                            print_event_set(p, U.n);
                            printf(", q=");
                            print_event_set(q, U.n);
                            printf("\n");
                            
                            printf("Intersection K^∞[Δ₁(p,q)=1] ∩ K^∞[Δ₂(p,q)=0] = ");
                            print_event_set(intersection, U.n);
                            printf(" (non-empty → agreeing to disagree possible!)\n");
                            
                            // Print relation matrix for small universes
                            if (U.N <= 16) {
                                printf("Credence relation matrix:\n");
                                rel_print_matrix(rel);
                            }
                        }
                        
                        // Progress reporting for large searches
                        if (total_tests % 50000 == 0) {
                            printf("Progress: %zu tests completed, %zu examples found\n", 
                                   total_tests, examples_found);
                        }
                    }
                }
            }
        }
    }
    
    printf("\n=== SEARCH COMPLETE ===\n");
    printf("Total tests performed: %zu\n", total_tests);
    printf("Examples found: %zu\n", examples_found);
    
    if (examples_found == 0) {
        printf("No agreeing to disagree examples found for this universe size.\n");
        printf("This supports Aumann's theorem for this parameter space.\n");
    } else {
        printf("Found %zu counterexamples to naive application of Aumann's theorem!\n", examples_found);
        printf("These demonstrate scenarios where agents can agree to disagree.\n");
    }
    
    return examples_found;
}

/* =============== Dilation Test Algorithm =============== */

/*
 * Test for dilation in agreeing to disagree scenarios.
 * 
 * Input:
 *   - rel: admissible credence relation
 *   - I1, I2: information partitions for agents 1 and 2
 *   - p, q: events to test for dilation
 *   - intersection_event: the event K^∞[Δ₁(p,q)=1] ∩ K^∞[Δ₂(p,q)=0] from test_agreeing_to_disagree
 *   - U: universe
 * 
 * Output:
 *   - Returns 0 if non-dilating for both agents at all worlds in intersection_event
 *   - Returns 1 if dilating for at least one agent at some world in intersection_event
 * 
 * Algorithm:
 *   For each world w in intersection_event:
 *     - Check if Δ(p,q) + Δ(q,p) ≠ 0 (global relation has some ordering)
 *     - For each agent i ∈ {1,2}:
 *       - Compute Δ^w_i(p) + Δ^w_i(q) where Δ^w_i(A) := Δ(A∧I_i(w), A∧I_i(w))
 *       - If Δ^w_i(p) + Δ^w_i(q) = 0, then agent i experiences dilation at world w
 */
int test_dilation(const Relation *rel, const Partition *I1, const Partition *I2,
                  uint64_t p, uint64_t q, uint64_t intersection_event, Universe U) {
    assert(rel && I1 && I2);
    assert(rel->U.N == U.N && rel->U.n == U.n);
    
    // If intersection event is empty, no dilation to test
    if (intersection_event == 0) {
        return 0;
    }
    
    // Check global relation has some ordering: Δ(p,q) + Δ(q,p) ≠ 0
    int delta_pq = rel_get(rel, p, q);
    int delta_qp = rel_get(rel, q, p);
    
    if (delta_pq + delta_qp == 0) {
        // Global relation has no ordering between p and q, no dilation possible
        return 0;
    }
    
    // Test each world in the intersection event
    for (size_t w = 0; w < U.n; w++) {
        // Check if world w is in the intersection event
        if (!(intersection_event & (1ULL << w))) {
            continue; // World w not in intersection, skip
        }
        
        // Test dilation for agent 1 at world w
        uint64_t info1_w = info_function(I1, w, U);  // I₁(w)
        
        // Compute Δ^w_1(p) = Δ(p∧I₁(w), p∧I₁(w)) and Δ^w_1(q) = Δ(q∧I₁(w), q∧I₁(w))
        uint64_t p_and_info1 = event_and(p, info1_w);
        uint64_t q_and_info1 = event_and(q, info1_w);
        
        int delta1_p = rel_get(rel, p_and_info1, p_and_info1);  // Should always be 1 (reflexivity)
        int delta1_q = rel_get(rel, q_and_info1, q_and_info1);  // Should always be 1 (reflexivity)
        
        // Actually we need Δ^w_1(p,q) and Δ^w_1(q,p) for proper dilation test
        // Δ^w_i(p,q) := Δ(p∧I_i(w), q∧I_i(w))
        int delta1_pq = rel_get(rel, p_and_info1, q_and_info1);
        int delta1_qp = rel_get(rel, q_and_info1, p_and_info1);
        
        if (delta1_pq + delta1_qp == 0) {
            // Agent 1 experiences dilation at world w
            return 1;
        }
        
        // Test dilation for agent 2 at world w
        uint64_t info2_w = info_function(I2, w, U);  // I₂(w)
        
        uint64_t p_and_info2 = event_and(p, info2_w);
        uint64_t q_and_info2 = event_and(q, info2_w);
        
        int delta2_pq = rel_get(rel, p_and_info2, q_and_info2);
        int delta2_qp = rel_get(rel, q_and_info2, p_and_info2);
        
        if (delta2_pq + delta2_qp == 0) {
            // Agent 2 experiences dilation at world w
            return 1;
        }
    }
    
    // No dilation found for any agent at any world in intersection
    return 0;
}


