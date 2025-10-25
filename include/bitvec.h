#ifndef BITVEC_H
#define BITVEC_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* =============== BitVec: packed bit-vector =============== */

typedef struct {
    size_t n_bits;      // how many bits are logically in use
    size_t n_words;     // how many 64-bit words allocated
    uint64_t *w;        // pointer to words
} BitVec;

/* Function declarations */

// Utility function to calculate required words for given bit count
size_t bv_words_for(size_t n_bits);

// BitVec creation and destruction
BitVec bv_make(size_t n_bits);
void bv_free(BitVec *v);

// BitVec operations
void bv_clear(BitVec *v);
void bv_set(BitVec *v, size_t i);
void bv_reset(BitVec *v, size_t i);
int bv_get(const BitVec *v, size_t i);

// BitVec logical operations
void bv_or(BitVec *dst, const BitVec *a);
void bv_and(BitVec *dst, const BitVec *a);
void bv_xor(BitVec *dst, const BitVec *a);

// BitVec comparison operations
int bv_is_subset(const BitVec *a, const BitVec *b);
int bv_is_disjoint(const BitVec *a, const BitVec *b);

// BitVec utility functions
void bv_print_bits(const BitVec *v);

#endif // BITVEC_H