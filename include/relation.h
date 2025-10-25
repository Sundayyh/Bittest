#ifndef RELATION_H
#define RELATION_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "bitvec.h"


/* =============== Universe and event encoding =============== */
/*
  Worlds: Ω = {w1,...,wn} with |Ω| = n.
  Events are subsets of Ω and are naturally encoded as n-bit integers.
  Let N = 2^n denote the number of events (power set size).
  - event index k ∈ [0, N) corresponds to the event whose characteristic
    vector is the n-bit binary of k (least significant bit = w1).
*/

typedef struct {
    size_t n;   // |Ω|
    size_t N;   // 2^n
} Universe;

/* Utility functions */
size_t pow2_size_t(size_t n);

/* Universe functions */
Universe uni_make(size_t n);

/* Event operations on n-bit integers (uint64_t for n<=64) */
uint64_t event_and(uint64_t a, uint64_t b);
uint64_t event_or(uint64_t a, uint64_t b);
uint64_t event_not(uint64_t a, size_t n);
int event_subset(uint64_t a, uint64_t b);
int event_disjoint(uint64_t a, uint64_t b);

/* =============== Relation: Matrix Representation =============== */
/*
  RELATION STRUCTURE (for reference - not tested in this session):
  - Relation: row[q] is an N-bit vector over columns p ∈ [0,N)
  - Each row[q] represents relationships from event q to all other events p
  - Δ(q,p) = 1 means there is a relation from event q to event p
  - This creates an N×N matrix where each row is a BitVec of N bits
*/

typedef struct {
    Universe U;   // n and N
    BitVec *row;  // length N; row[q] has N bits; bit p means Delta(q,p)=1
} Relation;

/* Relation creation and destruction */
Relation rel_make(Universe U);
void rel_free(Relation *R);

/* Relation accessors */
void rel_set(Relation *R, size_t q_idx, size_t p_idx, int val);
int rel_get(const Relation *R, size_t q_idx, size_t p_idx);
const BitVec* rel_row(const Relation *R, size_t q_idx);

/* Relation builders */
void rel_fill_subset_order(Relation *R);

/* Pretty printing functions */
void rel_print_matrix(const Relation *R);
void rel_print_row_ones(const Relation *R, size_t q);
void print_event_set(uint64_t event, size_t n_worlds);

/* Forward declaration to avoid circular dependency */
struct Partition;

/* Determinant function - computes [Δᵢ(p,q)=r] events */
uint64_t compute_determinant_event(const struct Partition *agent_partition, const Relation *global_relation, 
                                   uint64_t p, uint64_t q, int r, Universe U);

#endif // RELATION_H
