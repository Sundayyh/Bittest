#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "bitvec.h"

/* =============== BitVec: packed bit-vector =============== */


size_t bv_words_for(size_t n_bits) {
    return (n_bits + 63u) / 64u;
}

BitVec bv_make(size_t n_bits) {
    BitVec v;
    v.n_bits  = n_bits;
    v.n_words = bv_words_for(n_bits);
    v.w       = (uint64_t*)calloc(v.n_words, sizeof(uint64_t));
    return v;
}

void bv_free(BitVec *v) {
    if (v && v->w) { free(v->w); v->w = NULL; }
    v->n_bits = v->n_words = 0;
}

void bv_clear(BitVec *v) {
    memset(v->w, 0, v->n_words * sizeof(uint64_t));
}

void bv_set(BitVec *v, size_t i) {
    assert(i < v->n_bits);
    v->w[i >> 6] |= (uint64_t)1u << (i & 63u);
}

void bv_reset(BitVec *v, size_t i) {
    assert(i < v->n_bits);
    v->w[i >> 6] &= ~((uint64_t)1u << (i & 63u));
}

int bv_get(const BitVec *v, size_t i) {
    assert(i < v->n_bits);
    return (int)((v->w[i >> 6] >> (i & 63u)) & 1u);
}

void bv_or(BitVec *dst, const BitVec *a) {
    assert(dst->n_bits == a->n_bits);
    for (size_t i = 0; i < dst->n_words; ++i) dst->w[i] |= a->w[i];
}

void bv_and(BitVec *dst, const BitVec *a) {
    assert(dst->n_bits == a->n_bits);
    for (size_t i = 0; i < dst->n_words; ++i) dst->w[i] &= a->w[i];
}

void bv_xor(BitVec *dst, const BitVec *a) {
    assert(dst->n_bits == a->n_bits);
    for (size_t i = 0; i < dst->n_words; ++i) dst->w[i] ^= a->w[i];
}

/* Subset and disjointness for event-encodings when they are N-bit rows:
   NOTE: For events themselves we usually use n-bit integers (see below).
   These helpers are for N-bit BitVec rows. */
int bv_is_subset(const BitVec *a, const BitVec *b) {
    assert(a->n_bits == b->n_bits);
    for (size_t i = 0; i < a->n_words; ++i) {
        if ( (a->w[i] & ~b->w[i]) != 0 ) return 0;
    }
    return 1;
}

int bv_is_disjoint(const BitVec *a, const BitVec *b) {
    assert(a->n_bits == b->n_bits);
    for (size_t i = 0; i < a->n_words; ++i) {
        if ( (a->w[i] & b->w[i]) != 0 ) return 0;
    }
    return 1;
}

/* Helper function to print bits with separation every 4 bits */
void bv_print_bits(const BitVec *v) {
    if (!v || !v->w) {
        printf("(null bitvec)");
        return;
    }
    
    printf("0b");
    for (size_t i = 0; i < v->n_bits; ++i) {
        // Print bit (from most significant to least significant)
        size_t bit_index = v->n_bits - 1 - i;
        int bit = bv_get(v, bit_index);
        printf("%d", bit);
        
        // Add separator every 4 bits (but not at the end)
        if ((i + 1) % 4 == 0 && (i + 1) < v->n_bits) {
            printf(" ");
        }
    }
    printf("\n");
}

