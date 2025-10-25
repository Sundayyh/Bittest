#ifndef PARTITION_H
#define PARTITION_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "bitvec.h"
#include "relation.h"

/* =============== Information Partition Data Structure =============== */

/* Single partition: stores partition elements as events (n-bit integers) */
typedef struct {
    size_t n_parts;           // Number of partition elements
    uint64_t *parts;          // Array of partition elements (events as n-bit integers)
    BitVec knowledge_field;   // Cached knowledge field Kᵢ (N-bit vector over all events)
} Partition;

/* All partitions for a given universe */
typedef struct {
    Universe U;               // Universe (n worlds, N = 2^n events)
    size_t count;            // Number of partitions stored
    size_t capacity;         // Maximum partitions we can store
    Partition *partitions;   // Array of all partitions
} PartitionSet;

/* =============== Function Declarations =============== */

/* PartitionSet creation and management */
PartitionSet partset_make(Universe U);
void partset_free(PartitionSet *ps);
void partset_generate_all(PartitionSet *ps);

/* Individual partition operations */
Partition part_make_empty(Universe U);
void part_free(Partition *p);
void part_add_element(Partition *p, uint64_t event);
void part_compute_knowledge_field(Partition *p, Universe U);

/* Knowledge field operations */
BitVec knowledge_field_intersection(const Partition *p1, const Partition *p2, Universe U);
int is_in_knowledge_field(const Partition *p, uint64_t event);

/* Information function I_i(w) */
uint64_t info_function(const Partition *p, size_t world, Universe U);

/* Knowledge operator K_i(event) */
uint64_t knowledge_operator(const Partition *p, uint64_t event, Universe U);

/* Common knowledge operator K^∞(event) for intersected knowledge fields */
uint64_t common_knowledge_operator(const BitVec *knowledge_field, uint64_t target_event, Universe U);

/* Partition access and utilities */
const Partition* partset_get(const PartitionSet *ps, size_t index);
void part_print(const Partition *p, Universe U);
void partset_print_all(const PartitionSet *ps);

/* Bell number calculation */
size_t bell_number(size_t n);

#endif // PARTITION_H