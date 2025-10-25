#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "bitvec.h"
#include "relation.h"
#include "partition.h"

/* =============== Bell Numbers (for small universes) =============== */
static const size_t BELL_NUMBERS[] = {1, 1, 2, 5, 15, 52, 203, 877};

size_t bell_number(size_t n) {
    if (n >= sizeof(BELL_NUMBERS)/sizeof(BELL_NUMBERS[0])) {
        return 0; // Not supported for large n
    }
    return BELL_NUMBERS[n];
}

/* =============== PartitionSet Implementation =============== */

PartitionSet partset_make(Universe U) {
    PartitionSet ps;
    ps.U = U;
    ps.count = 0;
    ps.capacity = bell_number(U.n);
    ps.partitions = (Partition*)calloc(ps.capacity, sizeof(Partition));
    
    assert(ps.partitions && "Failed to allocate partition storage");
    assert(ps.capacity > 0 && "Universe too large or Bell number overflow");
    
    return ps;
}

void partset_free(PartitionSet *ps) {
    if (!ps || !ps->partitions) return;
    
    for (size_t i = 0; i < ps->count; i++) {
        part_free(&ps->partitions[i]);
    }
    free(ps->partitions);
    ps->partitions = NULL;
    ps->count = 0;
    ps->capacity = 0;
}

/* =============== Individual Partition Implementation =============== */

Partition part_make_empty(Universe U) {
    Partition p;
    p.n_parts = 0;
    p.parts = (uint64_t*)malloc(U.n * sizeof(uint64_t)); // At most n partition elements
    p.knowledge_field = bv_make(U.N);
    bv_clear(&p.knowledge_field);
    
    assert(p.parts && "Failed to allocate partition elements");
    return p;
}

void part_free(Partition *p) {
    if (!p) return;
    
    if (p->parts) {
        free(p->parts);
        p->parts = NULL;
    }
    bv_free(&p->knowledge_field);
    p->n_parts = 0;
}

void part_add_element(Partition *p, uint64_t event) {
    assert(p && p->parts);
    
    // Check if event is already in partition (avoid duplicates)
    for (size_t i = 0; i < p->n_parts; i++) {
        if (p->parts[i] == event) return;
    }
    
    p->parts[p->n_parts] = event;
    p->n_parts++;
}

/* Compute knowledge field K_i = closure under union and complement of partition */
void part_compute_knowledge_field(Partition *p, Universe U) {
    assert(p);
    
    // Clear the knowledge field
    bv_clear(&p->knowledge_field);
    
    // Knowledge field contains: ∅, Ω, all partition elements, and their unions
    // For small universes, we can enumerate all possible unions
    
    // Add empty set (event 0)
    bv_set(&p->knowledge_field, 0);
    
    // Add full set (event N-1 = 2^n - 1)
    bv_set(&p->knowledge_field, U.N - 1);
    
    // Add all partition elements
    for (size_t i = 0; i < p->n_parts; i++) {
        bv_set(&p->knowledge_field, p->parts[i]);
    }
    
    // Add all possible unions of partition elements
    // Enumerate all non-empty subsets of partition elements
    for (uint64_t subset = 1; subset < (1ULL << p->n_parts); subset++) {
        uint64_t union_result = 0;
        
        for (size_t i = 0; i < p->n_parts; i++) {
            if (subset & (1ULL << i)) {
                union_result |= p->parts[i]; // Union of events
            }
        }
        
        bv_set(&p->knowledge_field, union_result);
        
        // Also add complement
        uint64_t complement = event_not(union_result, U.n);
        bv_set(&p->knowledge_field, complement);
    }
    
    // Add complements of individual partition elements
    for (size_t i = 0; i < p->n_parts; i++) {
        uint64_t complement = event_not(p->parts[i], U.n);
        bv_set(&p->knowledge_field, complement);
    }
}

/* =============== Knowledge Field Operations =============== */

BitVec knowledge_field_intersection(const Partition *p1, const Partition *p2, Universe U) {
    assert(p1 && p2);
    
    BitVec intersection = bv_make(U.N);
    bv_clear(&intersection);
    
    // Intersection: event is in result iff it's in both knowledge fields
    for (size_t event = 0; event < U.N; event++) {
        if (bv_get(&p1->knowledge_field, event) && bv_get(&p2->knowledge_field, event)) {
            bv_set(&intersection, event);
        }
    }
    
    return intersection;
}

int is_in_knowledge_field(const Partition *p, uint64_t event) {
    assert(p);
    return bv_get(&p->knowledge_field, event);
}

/* =============== Information and Knowledge Functions =============== */

/* Information function I_i(w): find which partition element contains world w */
uint64_t info_function(const Partition *p, size_t world, Universe U) {
    assert(p && world < U.n);
    
    uint64_t world_event = 1ULL << world; // Single world as event
    
    // Find partition element that contains this world
    for (size_t i = 0; i < p->n_parts; i++) {
        if (p->parts[i] & world_event) {
            return p->parts[i]; // Return the partition element containing world
        }
    }
    
    // Should never reach here if partition is valid
    assert(0 && "World not found in any partition element");
    return 0;
}

/* Knowledge operator K_i(event): largest element in K_i contained in event */
uint64_t knowledge_operator(const Partition *p, uint64_t event, Universe U) {
    assert(p);
    
    uint64_t result = 0; // Start with empty set
    
    // Find largest event in knowledge field that is subset of given event
    for (size_t candidate = 0; candidate < U.N; candidate++) {
        if (bv_get(&p->knowledge_field, candidate)) {
            // Check if candidate ⊆ event
            if (event_subset(candidate, event)) {
                // Check if candidate is larger than current result
                if (!event_subset(candidate, result)) {
                    result = candidate;
                }
            }
        }
    }
    
    return result;
}

/* Common knowledge operator K^∞(event): largest element in knowledge_field ⊆ event 
 * This implements K^∞(event) = largest element of knowledge_field that is contained in event */
uint64_t common_knowledge_operator(const BitVec *knowledge_field, uint64_t target_event, Universe U) {
    uint64_t largest = 0;  // Empty set is always in knowledge field and subset of anything
    
    // Iterate through all events to find those in the knowledge field
    for (uint64_t candidate = 0; candidate < U.N; candidate++) {
        // Check if candidate is in the knowledge field
        if (bv_get(knowledge_field, candidate)) {
            // Check if candidate ⊆ target_event and candidate ⊇ current largest
            if (event_subset(candidate, target_event) && event_subset(largest, candidate)) {
                largest = candidate;
            }
        }
    }
    
    return largest;
}

/* =============== Partition Generation (Stirling Numbers approach) =============== */

/* Recursive helper for generating all partitions */
static void generate_partitions_recursive(PartitionSet *ps, uint64_t *current_partition, 
                                        size_t world, size_t max_part_used) {
    Universe U = ps->U;
    
    if (world == U.n) {
        // Base case: all worlds assigned, create partition
        Partition new_part = part_make_empty(U);
        
        // Convert world assignments to partition elements (events)
        for (size_t part_id = 0; part_id <= max_part_used; part_id++) {
            uint64_t part_event = 0;
            
            // Collect all worlds assigned to this partition element
            for (size_t w = 0; w < U.n; w++) {
                if (current_partition[w] == part_id) {
                    part_event |= (1ULL << w);
                }
            }
            
            if (part_event != 0) {
                part_add_element(&new_part, part_event);
            }
        }
        
        // Compute knowledge field for this partition
        part_compute_knowledge_field(&new_part, U);
        
        // Store partition (with bounds check)
        if (ps->count >= ps->capacity) {
            printf("ERROR: Generated more partitions (%zu) than capacity (%zu)\n", 
                   ps->count + 1, ps->capacity);
            part_free(&new_part);
            return;
        }
        
        ps->partitions[ps->count] = new_part;
        ps->count++;
        
        return;
    }
    
    // Assign current world to existing partition elements (0 to max_part_used)
    for (size_t part_id = 0; part_id <= max_part_used; part_id++) {
        current_partition[world] = part_id;
        generate_partitions_recursive(ps, current_partition, world + 1, max_part_used);
    }
    
    // Assign current world to a new partition element
    if (max_part_used + 1 < U.n) { // Can't have more parts than worlds
        current_partition[world] = max_part_used + 1;
        generate_partitions_recursive(ps, current_partition, world + 1, max_part_used + 1);
    }
}

void partset_generate_all(PartitionSet *ps) {
    assert(ps);
    
    // Clear existing partitions
    for (size_t i = 0; i < ps->count; i++) {
        part_free(&ps->partitions[i]);
    }
    ps->count = 0;
    
    // Generate all partitions using recursive approach
    uint64_t *current_partition = (uint64_t*)calloc(ps->U.n, sizeof(uint64_t));
    assert(current_partition);
    
    generate_partitions_recursive(ps, current_partition, 0, 0);
    
    free(current_partition);
    
    printf("Generated %zu partitions for %zu-world universe (Bell_%zu = %zu)\n", 
           ps->count, ps->U.n, ps->U.n, bell_number(ps->U.n));
}

/* =============== Access and Utility Functions =============== */

const Partition* partset_get(const PartitionSet *ps, size_t index) {
    assert(ps && index < ps->count);
    return &ps->partitions[index];
}

void part_print(const Partition *p, Universe U) {
    assert(p);
    
    printf("{ ");
    for (size_t i = 0; i < p->n_parts; i++) {
        if (i > 0) printf(", ");
        
        // Print partition element as set of worlds
        printf("{");
        int first = 1;
        for (size_t w = 0; w < U.n; w++) {
            if (p->parts[i] & (1ULL << w)) {
                if (!first) printf(",");
                printf("w%zu", w + 1);
                first = 0;
            }
        }
        printf("}");
    }
    printf(" }");
}

void partset_print_all(const PartitionSet *ps) {
    assert(ps);
    
    printf("All %zu partitions for %zu-world universe:\n", ps->count, ps->U.n);
    for (size_t i = 0; i < ps->count; i++) {
        printf("  Partition %zu: ", i);
        part_print(&ps->partitions[i], ps->U);
        printf("\n");
    }
}