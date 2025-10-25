#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "bitvec.h"
#include "relation.h"
#include "partition.h"

/* =============== Credence Relation Search Algorithms =============== */

/**
 * Generate all valid credence relations by systematic closure search
 * 
 * @param U Universe to work with (n worlds, N = 2^n events)
 * @param max_relations Maximum number of relations to store
 * @param output_relations Pointer to array that will be allocated and filled
 * @return Number of valid relations found
 * 
 * Algorithm:
 * 1. Start with base subset order relation (monotonicity axiom)
 * 2. Systematically flip each 0-bit to 1 in all possible combinations
 * 3. For each combination, compute transitive and disjoint-union closures
 * 4. Check if resulting relation satisfies all credence axioms
 * 5. Use hash table to deduplicate identical relations
 * 6. Store unique valid relations up to max_relations limit
 * 
 * Memory requirements for max_relations = 10000:
 * - 3-world (N=8): ~0.6 MB total
 * - 4-world (N=16): ~5.1 MB total  
 * - 5-world (N=32): ~40 MB total
 */
size_t generate_credence_relations(Universe U, size_t max_relations, Relation **output_relations);

/**
 * Generate all valid credence relations using closure computation (original algorithm)
 * 
 * @param U Universe to work with (n worlds, N = 2^n events)
 * @param max_relations Maximum number of relations to store
 * @param output_relations Pointer to array that will be allocated and filled
 * @return Number of valid relations found
 * 
 * Original Algorithm:
 * 1. Start with base subset order relation (monotonicity axiom)
 * 2. Systematically flip each 0-bit to 1 in all possible combinations
 * 3. For each combination, compute transitive closure using Floyd-Warshall
 * 4. Compute disjoint-union closure iteratively until fixed point
 * 5. Check if resulting relation satisfies all credence axioms
 * 6. Use hash table to deduplicate identical relations
 * 
 * Note: This is the original closure-based approach, slower but more thorough
 * than the improved direct axiom checking algorithm.
 */
size_t generate_credence_relations_closure(Universe U, size_t max_relations, Relation **output_relations);

/**
 * Free array of relations returned by generate_credence_relations
 * 
 * @param relations Array of relations to free
 * @param count Number of relations in array
 */
void free_credence_relations(Relation *relations, size_t count);

/* =============== Analysis and Utility Functions =============== */

/**
 * Print summary statistics about a credence relation
 * 
 * @param R Relation to analyze
 * @param index Index number for display
 */
void print_relation_stats(const Relation *R, size_t index);

/**
 * Print sample of relations for inspection
 * 
 * @param relations Array of relations
 * @param count Total number of relations
 * @param sample_size Maximum number to print
 */
void print_sample_relations(const Relation *relations, size_t count, size_t sample_size);

/* =============== Common Knowledge and Agreeing to Disagree =============== */

/**
 * Test for agreeing to disagree scenario
 * 
 * @param rel Admissible credence relation ⪯
 * @param I1 Information partition for agent 1  
 * @param I2 Information partition for agent 2 (must be distinct from I1)
 * @param p First event to test agreement on
 * @param q Second event to test agreement on  
 * @param U Universe containing all worlds
 * @return Intersection K^∞[Δ₁(p,q)=1] ∩ K^∞[Δ₂(p,q)=0]; 0 if empty
 * 
 * Mathematical definition:
 * - [Δᵢ(p,q)=r] = {w∈Ω: Δ^w_i(p,q) = r} where Δ^w_i(p,q) := Δ(p∧Iᵢ(w), q∧Iᵢ(w))  
 * - K^∞[E] = largest event in K₁∩K₂ that is contained in E
 * - Non-empty intersection means agents can agree to disagree on p vs q
 */
uint64_t test_agreeing_to_disagree(const Relation *rel, const Partition *I1, const Partition *I2,
                                  uint64_t p, uint64_t q, Universe U);

/**
 * Comprehensive search for agreeing to disagree examples
 * 
 * @param relations Array of valid credence relations to test
 * @param rel_count Number of relations in array
 * @param partitions Array of information partitions to test
 * @param part_count Number of partitions in array
 * @param U Universe
 * @return Total number of agreeing to disagree examples found
 * 
 * Algorithm:
 * 1. Test all combinations of (relation, partition_pair, event_pair)
 * 2. For each combination, compute K^∞[Δ₁(p,q)=1] ∩ K^∞[Δ₂(p,q)=0]
 * 3. Report all non-empty intersections as counterexamples to Aumann's theorem
 * 4. Print detailed information for each example found
 */
size_t search_agreeing_to_disagree_examples(const Relation *relations, size_t rel_count,
                                           const Partition *partitions, size_t part_count,
                                           Universe U);

/**
 * Test for dilation in agreeing to disagree scenarios
 * 
 * @param rel Admissible credence relation ⪯
 * @param I1 Information partition for agent 1
 * @param I2 Information partition for agent 2  
 * @param p First event to test for dilation
 * @param q Second event to test for dilation
 * @param intersection_event The event K^∞[Δ₁(p,q)=1] ∩ K^∞[Δ₂(p,q)=0] from test_agreeing_to_disagree
 * @param U Universe containing all worlds
 * @return 0 if non-dilating for both agents at all worlds in intersection_event; 1 if dilating
 * 
 * Mathematical definition:
 * For each world w in intersection_event:
 * - Check if Δ(p,q) + Δ(q,p) ≠ 0 (global relation has some ordering)
 * - For each agent i ∈ {1,2}: if Δ^w_i(p,q) + Δ^w_i(q,p) = 0, then agent i experiences dilation at w
 * - Δ^w_i(p,q) := Δ(p∧I_i(w), q∧I_i(w)) where I_i(w) is agent i's information at world w
 */
int test_dilation(const Relation *rel, const Partition *I1, const Partition *I2,
                  uint64_t p, uint64_t q, uint64_t intersection_event, Universe U);

#endif // ALGORITHMS_H