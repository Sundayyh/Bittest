#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "bitvec.h"
#include "relation.h"
#include "partition.h"  // Need this for partition operations


/* =============== Universe and event encoding =============== */
/*
  Worlds: Ω = {w1,...,wn} with |Ω| = n.
  Events are subsets of Ω and are naturally encoded as n-bit integers.
  Let N = 2^n denote the number of events (power set size).
  - event index k ∈ [0, N) corresponds to the event whose characteristic
    vector is the n-bit binary of k (least significant bit = w1).
*/


/* n -> N=2^n; returns 0 if n>63 and you rely on 1ULL<<n overflow; for n<=20 or so you're safe */
size_t pow2_size_t(size_t n) {
    return (n >= (8*sizeof(size_t))) ? 0 : ((size_t)1u << n);
}

Universe uni_make(size_t n) {
    Universe U;
    U.n = n;
    U.N = pow2_size_t(n);
    assert(U.N > 0 && "n too large for size_t bitshift");
    return U;
}

/* Quick set ops on n-bit event encodings (uint64_t for n<=64) */
uint64_t event_and(uint64_t a, uint64_t b) { return a & b; }
uint64_t event_or (uint64_t a, uint64_t b) { return a | b; }
uint64_t event_not(uint64_t a, size_t n) {
    /* Flip only the low n bits */
    if (n == 64) return ~a;
    uint64_t mask = (n == 64 ? ~0ULL : (((uint64_t)1ULL << n) - 1ULL));
    return (~a) & mask;
}
int event_subset(uint64_t a, uint64_t b) { return ( (a & ~b) == 0 ); }
int event_disjoint(uint64_t a, uint64_t b) { return ( (a & b) == 0 ); }




/* =============== Relation: row[q] is an N-bit vector over columns p ∈ [0,N) =============== */


/* Allocate an empty relation (all zeros). */
Relation rel_make(Universe U) {
    Relation R;
    R.U = U;
    R.row = (BitVec*)malloc(U.N * sizeof(BitVec));
    for (size_t q = 0; q < U.N; ++q) {
        R.row[q] = bv_make(U.N);
        bv_clear(&R.row[q]);
    }
    return R;
}

void rel_free(Relation *R) {
    if (!R || !R->row) return;
    for (size_t q = 0; q < R->U.N; ++q) bv_free(&R->row[q]);
    free(R->row);
    R->row = NULL;
}

/* Accessors for Δ(q,p) */
void rel_set(Relation *R, size_t q_idx, size_t p_idx, int val) {
    assert(q_idx < R->U.N && p_idx < R->U.N);
    if (val) bv_set(&R->row[q_idx], p_idx);
    else     bv_reset(&R->row[q_idx], p_idx);
}

int rel_get(const Relation *R, size_t q_idx, size_t p_idx) {
    assert(q_idx < R->U.N && p_idx < R->U.N);
    return bv_get(&R->row[q_idx], p_idx);
}

/* Convenience: get a const pointer to row[q] */
const BitVec* rel_row(const Relation *R, size_t q_idx) {
    assert(q_idx < R->U.N);
    return &R->row[q_idx];
}

/* =============== Builders =============== */

/* Build the base monotone relation: Δ(q,p)=1 iff q ⊆ p (i.e., the subset partial order) */
void rel_fill_subset_order(Relation *R) {
    size_t N = R->U.N;
    for (size_t q = 0; q < N; ++q) {
        for (size_t p = 0; p < N; ++p) {
            int val = (((uint64_t)q & ~((uint64_t)p)) == 0ULL); // q ⊆ p
            if (val) bv_set(&R->row[q], p);
        }
    }
}


/* =============== Determinant Function Operations =============== */

/**
 * Compute the event [Δᵢ(p,q)=r] = {w∈Ω: Δʷᵢ(p,q)= r}
 * 
 * This computes the set of worlds where agent i's local credence relation
 * either agrees (r=1) or disagrees (r=0) with the global relation.
 * 
 * @param partition Agent i's information partition
 * @param R Global credence relation Δ
 * @param p Event p  
 * @param q Event q
 * @param r Target value (0 or 1)
 * @param U Universe
 * @return Event (as n-bit integer) representing all worlds satisfying the condition
 * 
 * Mathematical definition:
 * Δʷᵢ(p,q) := Δ(p∧Iᵢ(w), q∧Iᵢ(w))
 * [Δᵢ(p,q)=r] = {w∈Ω: Δʷᵢ(p,q)= r}
 */
uint64_t compute_determinant_event(const struct Partition *partition, const Relation *R, 
                                   uint64_t p, uint64_t q, int r, Universe U) {
    assert(partition && R);
    assert(R->U.N == U.N && R->U.n == U.n);
    assert(r == 0 || r == 1);
    
    uint64_t result_event = 0;
    
    // Iterate through all worlds w in Ω
    for (size_t w = 0; w < U.n; w++) {
        // Get agent i's information at world w: Iᵢ(w)
        uint64_t info_w = info_function(partition, w, U);
        
        // Compute p ∧ Iᵢ(w) and q ∧ Iᵢ(w)
        uint64_t p_and_info = event_and(p, info_w);
        uint64_t q_and_info = event_and(q, info_w);
        
        // Look up Δ(p∧Iᵢ(w), q∧Iᵢ(w)) in the relation
        int delta_local = rel_get(R, p_and_info, q_and_info);
        
        // Check if Δʷᵢ(p,q) = r
        if (delta_local == r) {
            // Add world w to the result event
            result_event |= (1ULL << w);
        }
    }
    
    return result_event;
}


/* =============== Pretty printing (for quick inspection) =============== */

void rel_print_matrix(const Relation *R) {
    size_t N = R->U.N;
    for (size_t q = 0; q < N; ++q) {
        for (size_t p = 0; p < N; ++p) {
            putchar(rel_get(R, q, p) ? '1' : '0');
            if (p + 1 < N) putchar(' ');
        }
        putchar('\n');
    }
}

/* Print a single row[q] as a list of 1-positions (columns p) */
void rel_print_row_ones(const Relation *R, size_t q) {
    const BitVec *rv = &R->row[q];
    printf("row[%zu]: {", q);
    int first = 1;
    for (size_t p = 0; p < rv->n_bits; ++p) {
        if (bv_get(rv, p)) {
            if (!first) printf(", ");
            printf("%zu", p);
            first = 0;
        }
    }
    printf("}\n");
}

/* Print event as set notation {w1,w2,...} */
void print_event_set(uint64_t event, size_t n_worlds) {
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

