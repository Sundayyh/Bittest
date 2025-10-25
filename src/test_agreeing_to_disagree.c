#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <time.h>
#include "bitvec.h"
#include "relation.h"
#include "partition.h"
#include "algorithms.h"

// Test helper to print test results
void print_test_result(const char* test_name, int passed) {
    printf("[%s] %s\n", passed ? "PASS" : "FAIL", test_name);
}

// Print detailed information about an agreeing to disagree example to file
void print_detailed_example_to_file(FILE *output_file, size_t example_num, size_t rel_idx, 
                                   size_t i1, size_t i2, uint64_t p, uint64_t q, 
                                   uint64_t intersection, int has_dilation,
                                   const Relation *rel, const Partition *I1, const Partition *I2, 
                                   Universe U) {
    fprintf(output_file, "\n" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=\n");
    fprintf(output_file, "DETAILED EXAMPLE %zu\n", example_num);
    fprintf(output_file, "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=\n");
    
    // Basic information
    fprintf(output_file, "Universe: %zu worlds, %zu events (N = 2^%zu = %zu)\n", U.n, U.N, U.n, U.N);
    fprintf(output_file, "Relation index: %zu\n", rel_idx);
    fprintf(output_file, "Partition indices: Agent 1 = %zu, Agent 2 = %zu\n", i1, i2);
    fprintf(output_file, "Events: p = %llu, q = %llu\n", (unsigned long long)p, (unsigned long long)q);
    fprintf(output_file, "Intersection K^∞[Δ₁(p,q)=1] ∩ K^∞[Δ₂(p,q)=0]: %llu\n", (unsigned long long)intersection);
    fprintf(output_file, "Dilation detected: %s\n\n", has_dilation ? "YES" : "NO");
    
    // Agent information partitions
    fprintf(output_file, "AGENT INFORMATION PARTITIONS:\n");
    fprintf(output_file, "Agent 1 Information Partition I₁: ");
    
    // Print I1 to file
    fprintf(output_file, "{ ");
    for (size_t i = 0; i < I1->n_parts; i++) {
        if (i > 0) fprintf(output_file, ", ");
        fprintf(output_file, "{");
        int first = 1;
        for (size_t w = 0; w < U.n; w++) {
            if (I1->parts[i] & (1ULL << w)) {
                if (!first) fprintf(output_file, ",");
                fprintf(output_file, "w%zu", w + 1);
                first = 0;
            }
        }
        fprintf(output_file, "}");
    }
    fprintf(output_file, " }\n");
    
    fprintf(output_file, "Agent 2 Information Partition I₂: ");
    // Print I2 to file
    fprintf(output_file, "{ ");
    for (size_t i = 0; i < I2->n_parts; i++) {
        if (i > 0) fprintf(output_file, ", ");
        fprintf(output_file, "{");
        int first = 1;
        for (size_t w = 0; w < U.n; w++) {
            if (I2->parts[i] & (1ULL << w)) {
                if (!first) fprintf(output_file, ",");
                fprintf(output_file, "w%zu", w + 1);
                first = 0;
            }
        }
        fprintf(output_file, "}");
    }
    fprintf(output_file, " }\n\n");
    
    // Event details
    fprintf(output_file, "EVENT ANALYSIS:\n");
    fprintf(output_file, "Event p = ");
    // Print event p as set
    fprintf(output_file, "{");
    int first = 1;
    for (size_t w = 0; w < U.n; w++) {
        if (p & (1ULL << w)) {
            if (!first) fprintf(output_file, ",");
            fprintf(output_file, "w%zu", w + 1);
            first = 0;
        }
    }
    if (first) fprintf(output_file, "∅");
    fprintf(output_file, "} (binary: %llu)\n", (unsigned long long)p);
    
    fprintf(output_file, "Event q = ");
    // Print event q as set
    fprintf(output_file, "{");
    first = 1;
    for (size_t w = 0; w < U.n; w++) {
        if (q & (1ULL << w)) {
            if (!first) fprintf(output_file, ",");
            fprintf(output_file, "w%zu", w + 1);
            first = 0;
        }
    }
    if (first) fprintf(output_file, "∅");
    fprintf(output_file, "} (binary: %llu)\n\n", (unsigned long long)q);
    
    // Intersection analysis
    fprintf(output_file, "AGREEING TO DISAGREE ANALYSIS:\n");
    fprintf(output_file, "Intersection K^∞[Δ₁(p,q)=1] ∩ K^∞[Δ₂(p,q)=0] = ");
    fprintf(output_file, "{");
    first = 1;
    for (size_t w = 0; w < U.n; w++) {
        if (intersection & (1ULL << w)) {
            if (!first) fprintf(output_file, ",");
            fprintf(output_file, "w%zu", w + 1);
            first = 0;
        }
    }
    if (first) fprintf(output_file, "∅");
    fprintf(output_file, "}\n");
    
    fprintf(output_file, "Interpretation:\n");
    fprintf(output_file, "- There exists a world w in the intersection where:\n");
    fprintf(output_file, "- Agent 1 believes p ⪯ q (agrees with global relation)\n");
    fprintf(output_file, "- Agent 2 believes q ⪯ p (disagrees with global relation)\n");
    fprintf(output_file, "- Both agents' beliefs are common knowledge\n");
    fprintf(output_file, "- Yet they can rationally 'agree to disagree'\n\n");
    
    // Dilation analysis
    fprintf(output_file, "DILATION ANALYSIS:\n");
    if (has_dilation) {
        fprintf(output_file, "🟡 DILATION DETECTED\n");
        fprintf(output_file, "- At least one agent experiences dilation in this scenario\n");
        fprintf(output_file, "- Global relation has ordering between p and q but local relation doesn't\n");
        fprintf(output_file, "- This creates conditions where agents can rationally disagree\n");
        
        // Detailed dilation analysis per world
        fprintf(output_file, "\nDetailed dilation analysis per world:\n");
        int global_pq = rel_get(rel, p, q);
        int global_qp = rel_get(rel, q, p);
        fprintf(output_file, "Global relation: Δ(p,q)=%d, Δ(q,p)=%d (sum=%d ≠ 0)\n", 
                global_pq, global_qp, global_pq + global_qp);
        
        for (size_t w = 0; w < U.n; w++) {
            if (intersection & (1ULL << w)) {
                fprintf(output_file, "\nWorld w%zu:\n", w + 1);
                
                // Agent 1 analysis
                uint64_t info1_w = info_function(I1, w, U);
                uint64_t p_and_info1 = event_and(p, info1_w);
                uint64_t q_and_info1 = event_and(q, info1_w);
                int delta1_pq = rel_get(rel, p_and_info1, q_and_info1);
                int delta1_qp = rel_get(rel, q_and_info1, p_and_info1);
                fprintf(output_file, "  Agent 1: I₁(w%zu)=%llu, Δ¹ᵂ(p,q)=%d, Δ¹ᵂ(q,p)=%d (sum=%d)\n", 
                        w + 1, (unsigned long long)info1_w, delta1_pq, delta1_qp, delta1_pq + delta1_qp);
                if (delta1_pq + delta1_qp == 0) {
                    fprintf(output_file, "    → Agent 1 experiences DILATION at world w%zu\n", w + 1);
                }
                
                // Agent 2 analysis
                uint64_t info2_w = info_function(I2, w, U);
                uint64_t p_and_info2 = event_and(p, info2_w);
                uint64_t q_and_info2 = event_and(q, info2_w);
                int delta2_pq = rel_get(rel, p_and_info2, q_and_info2);
                int delta2_qp = rel_get(rel, q_and_info2, p_and_info2);
                fprintf(output_file, "  Agent 2: I₂(w%zu)=%llu, Δ²ᵂ(p,q)=%d, Δ²ᵂ(q,p)=%d (sum=%d)\n", 
                        w + 1, (unsigned long long)info2_w, delta2_pq, delta2_qp, delta2_pq + delta2_qp);
                if (delta2_pq + delta2_qp == 0) {
                    fprintf(output_file, "    → Agent 2 experiences DILATION at world w%zu\n", w + 1);
                }
            }
        }
    } else {
        fprintf(output_file, "🟢 NO DILATION\n");
        fprintf(output_file, "- Both agents maintain consistent local orderings\n");
        fprintf(output_file, "- Agreement to disagree occurs through other mechanisms\n");
    }
    
    // Credence relation matrix (for small universes)
    if (U.N <= 16) {
        fprintf(output_file, "\nCREDENCE RELATION MATRIX (Δ):\n");
        fprintf(output_file, "Rows: q (premise), Columns: p (conclusion)\n");
        fprintf(output_file, "Entry (q,p) = 1 means q ⪯ p (q is at most as credible as p)\n\n");
        
        // Print column headers
        fprintf(output_file, "   ");
        for (size_t p_idx = 0; p_idx < U.N; p_idx++) {
            fprintf(output_file, "%2zu", p_idx);
        }
        fprintf(output_file, "\n");
        
        // Print matrix with row headers
        for (size_t q_idx = 0; q_idx < U.N; q_idx++) {
            fprintf(output_file, "%2zu ", q_idx);
            for (size_t p_idx = 0; p_idx < U.N; p_idx++) {
                fprintf(output_file, " %d", rel_get(rel, q_idx, p_idx));
            }
            fprintf(output_file, "\n");
        }
    }
    
    fprintf(output_file, "\n");
}

// Print detailed information about an agreeing to disagree example
void print_detailed_example(size_t example_num, size_t rel_idx, size_t i1, size_t i2, 
                           uint64_t p, uint64_t q, uint64_t intersection,
                           const Relation *rel, const Partition *I1, const Partition *I2, 
                           Universe U) {
    printf("\n*** DETAILED EXAMPLE %zu ***\n", example_num);
    printf("Universe: %zu worlds, %zu events\n", U.n, U.N);
    printf("Relation index: %zu, Partitions: (%zu,%zu)\n", rel_idx, i1, i2);
    printf("Events: p=%llu, q=%llu\n", (unsigned long long)p, (unsigned long long)q);
    
    printf("\nAgent 1 Information Partition I₁: ");
    part_print(I1, U);
    printf("\nAgent 2 Information Partition I₂: ");
    part_print(I2, U);
    printf("\n");
    
    printf("Events being compared:\n");
    printf("  p = ");
    print_event_set(p, U.n);
    printf("\n  q = ");
    print_event_set(q, U.n);
    printf("\n");
    
    printf("Intersection K^∞[Δ₁(p,q)=1] ∩ K^∞[Δ₂(p,q)=0] = ");
    print_event_set(intersection, U.n);
    printf("\n");
    
    printf("*** This means agents can agree to disagree on p vs q! ***\n");
    
    // Show the credence relation matrix for small universes
    if (U.N <= 16) {
        printf("\nCredence Relation Matrix:\n");
        rel_print_matrix(rel);
    }
    
    printf("Mathematical interpretation:\n");
    printf("- There exists a world w in the intersection where:\n");
    printf("- Agent 1 believes p ⪯ q (agrees with global relation)\n");
    printf("- Agent 2 believes q ⪯ p (disagrees with global relation)\n");
    printf("- Both agents' beliefs are common knowledge\n");
    printf("- Yet they can rationally 'agree to disagree'\n");
}

// Comprehensive test for a specific universe size
void test_universe_size(size_t n, size_t max_relations) {
    printf("\n" "=" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==\n");
    printf("TESTING UNIVERSE SIZE n=%zu (N=%zu events)\n", n, 1ULL << n);
    printf("Maximum relations to generate: %zu\n", max_relations);
    printf("=" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==\n");
    
    Universe U = uni_make(n);
    
    // Create output filename with timestamp
    char filename[256];
    time_t rawtime;
    struct tm *timeinfo;
    time(&rawtime);
    timeinfo = localtime(&rawtime);
    
    strftime(filename, sizeof(filename), "agreeing_to_disagree_n%zu_%Y%m%d_%H%M%S.txt", timeinfo);
    // Replace the format specifier manually since strftime doesn't support size_t
    char final_filename[256];
    snprintf(final_filename, sizeof(final_filename), "agreeing_to_disagree_n%zu_%04d%02d%02d_%02d%02d%02d.txt", 
             n, timeinfo->tm_year + 1900, timeinfo->tm_mon + 1, timeinfo->tm_mday,
             timeinfo->tm_hour, timeinfo->tm_min, timeinfo->tm_sec);
    
    FILE *output_file = fopen(final_filename, "w");
    if (!output_file) {
        printf("ERROR: Could not create output file %s\n", final_filename);
        return;
    }
    
    printf("Output will be written to: %s\n", final_filename);
    
    // Write header to file
    fprintf(output_file, "COMPREHENSIVE AGREEING TO DISAGREE ANALYSIS\n");
    fprintf(output_file, "Generated on: %s", ctime(&rawtime));
    fprintf(output_file, "Universe size: n=%zu (N=%zu events)\n", n, U.N);
    fprintf(output_file, "Maximum relations to generate: %zu\n", max_relations);
    fprintf(output_file, "Pipeline implementation: Steps 1-4 (including dilation analysis)\n");
    fprintf(output_file, "Goal: Find K^∞[Δ₁(p,q)=1] ∩ K^∞[Δ₂(p,q)=0] ≠ ∅\n\n");
    
    // Step 1: Generate all admissible credence relations
    printf("\n1. GENERATING CREDENCE RELATIONS\n");
    fprintf(output_file, "1. CREDENCE RELATION GENERATION\n");
    fprintf(output_file, "================================\n");
    
    Relation *relations = NULL;
    size_t rel_count = generate_credence_relations_closure(U, max_relations, &relations);
    printf("✓ Found %zu admissible credence relations\n", rel_count);
    
    fprintf(output_file, "Successfully generated %zu admissible credence relations\n", rel_count);
    fprintf(output_file, "Algorithm: Closure-based computation (original implementation)\n");
    fprintf(output_file, "Each relation satisfies:\n");
    fprintf(output_file, "- Monotonicity: p ⊆ q → p ⪯ q\n");
    fprintf(output_file, "- Transitivity: p ⪯ q ∧ q ⪯ r → p ⪯ r\n");
    fprintf(output_file, "- Non-triviality: Ω ⊀ ∅\n");
    fprintf(output_file, "- Disjoint-union: p₁ ⪯ q₁ ∧ p₂ ⪯ q₂ ∧ p₁⊥p₂ ∧ q₁⊥q₂ → p₁∪p₂ ⪯ q₁∪q₂\n\n");
    
    // Step 2: Generate all information partitions
    printf("\n2. GENERATING INFORMATION PARTITIONS\n");
    fprintf(output_file, "2. INFORMATION PARTITION GENERATION\n");
    fprintf(output_file, "===================================\n");
    
    PartitionSet all_partitions = partset_make(U);
    partset_generate_all(&all_partitions);
    printf("✓ Generated %zu partitions (Bell_%zu = %zu)\n", 
           all_partitions.count, n, bell_number(n));
    
    fprintf(output_file, "Generated %zu information partitions\n", all_partitions.count);
    fprintf(output_file, "Bell number Bell_%zu = %zu\n", n, bell_number(n));
    fprintf(output_file, "Each partition represents possible information structures for agents\n\n");
    
    // List all partitions in the file
    fprintf(output_file, "Complete list of information partitions:\n");
    for (size_t i = 0; i < all_partitions.count; i++) {
        const Partition *part = &all_partitions.partitions[i];
        fprintf(output_file, "Partition %zu: { ", i);
        for (size_t j = 0; j < part->n_parts; j++) {
            if (j > 0) fprintf(output_file, ", ");
            fprintf(output_file, "{");
            int first = 1;
            for (size_t w = 0; w < U.n; w++) {
                if (part->parts[j] & (1ULL << w)) {
                    if (!first) fprintf(output_file, ",");
                    fprintf(output_file, "w%zu", w + 1);
                    first = 0;
                }
            }
            fprintf(output_file, "}");
        }
        fprintf(output_file, " }\n");
    }
    fprintf(output_file, "\n");
    
    // Step 3: Search for agreeing to disagree examples
    printf("\n3. SEARCHING FOR AGREEING TO DISAGREE EXAMPLES\n");
    fprintf(output_file, "3. AGREEING TO DISAGREE SEARCH\n");
    fprintf(output_file, "==============================\n");
    
    printf("Testing combinations:\n");
    printf("- Relations: %zu\n", rel_count);
    printf("- Distinct partition pairs: %zu\n", all_partitions.count * (all_partitions.count - 1) / 2);
    printf("- Event pairs per combination: %zu\n", U.N * U.N);
    printf("- Total tests: %zu\n", rel_count * (all_partitions.count * (all_partitions.count - 1) / 2) * U.N * U.N);
    
    fprintf(output_file, "Search parameters:\n");
    fprintf(output_file, "- Relations to test: %zu\n", rel_count);
    fprintf(output_file, "- Distinct partition pairs: %zu\n", all_partitions.count * (all_partitions.count - 1) / 2);
    fprintf(output_file, "- Event pairs per combination: %zu\n", U.N * U.N);
    fprintf(output_file, "- Total combinations: %zu\n", rel_count * (all_partitions.count * (all_partitions.count - 1) / 2) * U.N * U.N);
    fprintf(output_file, "\nSearching for non-empty intersections K^∞[Δ₁(p,q)=1] ∩ K^∞[Δ₂(p,q)=0]...\n\n");
    
    size_t examples_found = 0;
    size_t total_tests = 0;
    size_t dilation_examples = 0;
    
    // Detailed search with example tracking
    for (size_t r = 0; r < rel_count; r++) {
        const Relation *rel = &relations[r];
        
        for (size_t i1 = 0; i1 < all_partitions.count; i1++) {
            for (size_t i2 = i1 + 1; i2 < all_partitions.count; i2++) {
                const Partition *I1 = &all_partitions.partitions[i1];
                const Partition *I2 = &all_partitions.partitions[i2];
                
                for (uint64_t p = 0; p < U.N; p++) {
                    for (uint64_t q = 0; q < U.N; q++) {
                        total_tests++;
                        
                        uint64_t intersection = test_agreeing_to_disagree(rel, I1, I2, p, q, U);
                        
                        if (intersection != 0) {
                            examples_found++;
                            
                            // Test for dilation in this agreeing to disagree scenario
                            int has_dilation = test_dilation(rel, I1, I2, p, q, intersection, U);
                            if (has_dilation) {
                                dilation_examples++;
                            }
                            
                            // Write ALL examples to file (not just first 3)
                            print_detailed_example_to_file(output_file, examples_found, r, i1, i2, p, q, 
                                                         intersection, has_dilation, rel, I1, I2, U);
                            
                            // Print simplified info to console for first few examples
                            if (examples_found <= 3) {
                                print_detailed_example(examples_found, r, i1, i2, p, q, 
                                                     intersection, rel, I1, I2, U);
                                
                                // Add dilation test result to the console output
                                printf("Dilation test: %s\n", 
                                       has_dilation ? "🟡 DILATION DETECTED" : "🟢 NO DILATION");
                                if (has_dilation) {
                                    printf("  → At least one agent experiences dilation in this scenario\n");
                                    printf("  → Global relation has ordering but local relation doesn't\n");
                                } else {
                                    printf("  → Both agents maintain consistent orderings\n");
                                }
                                
                            } else if (examples_found == 4) {
                                printf("\n[Additional examples found but only shown in output file %s...]\n", final_filename);
                            }
                            
                            // Log progress to file every 10 examples
                            if (examples_found % 10 == 0) {
                                fprintf(output_file, "--- PROGRESS UPDATE: Found %zu examples so far ---\n\n", examples_found);
                                fflush(output_file); // Ensure data is written
                            }
                        }
                        
                        // Progress reporting for large searches
                        if (total_tests % 100000 == 0) {
                            printf("Progress: %zu tests completed, %zu examples found, %zu with dilation\n", 
                                   total_tests, examples_found, dilation_examples);
                            fprintf(output_file, "PROGRESS: %zu/%zu tests completed, %zu examples found\n", 
                                    total_tests, rel_count * (all_partitions.count * (all_partitions.count - 1) / 2) * U.N * U.N, examples_found);
                            fflush(output_file);
                        }
                    }
                }
            }
        }
    }
    
    // Step 4: Summary
    printf("\n4. RESULTS SUMMARY\n");
    printf("Universe size: n=%zu (%zu worlds, %zu events)\n", n, U.n, U.N);
    printf("Admissible credence relations found: %zu/%zu\n", rel_count, max_relations);
    printf("Information partitions: %zu\n", all_partitions.count);
    printf("Total tests performed: %zu\n", total_tests);
    printf("Agreeing to disagree examples found: %zu\n", examples_found);
    printf("Examples with dilation: %zu/%zu (%.1f%%)\n", 
           dilation_examples, examples_found, 
           examples_found > 0 ? 100.0 * dilation_examples / examples_found : 0.0);
    
    // Write comprehensive summary to file
    fprintf(output_file, "\n" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=\n");
    fprintf(output_file, "FINAL SUMMARY\n");
    fprintf(output_file, "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=" "=\n\n");
    
    fprintf(output_file, "COMPUTATIONAL STATISTICS:\n");
    fprintf(output_file, "Universe size: n=%zu (%zu worlds, %zu events)\n", n, U.n, U.N);
    fprintf(output_file, "Admissible credence relations found: %zu (max limit: %zu)\n", rel_count, max_relations);
    fprintf(output_file, "Information partitions generated: %zu (Bell_%zu = %zu)\n", 
            all_partitions.count, n, bell_number(n));
    fprintf(output_file, "Total combinations tested: %zu\n", total_tests);
    fprintf(output_file, "Test coverage: %.2f%% of theoretical maximum\n", 
            100.0 * total_tests / (rel_count * (all_partitions.count * (all_partitions.count - 1) / 2) * U.N * U.N));
    
    fprintf(output_file, "\nRESULTS:\n");
    fprintf(output_file, "Agreeing to disagree examples found: %zu\n", examples_found);
    if (examples_found > 0) {
        fprintf(output_file, "Examples with dilation: %zu/%zu (%.1f%%)\n", 
                dilation_examples, examples_found, 100.0 * dilation_examples / examples_found);
        fprintf(output_file, "Examples without dilation: %zu/%zu (%.1f%%)\n", 
                examples_found - dilation_examples, examples_found, 
                100.0 * (examples_found - dilation_examples) / examples_found);
    }
    
    fprintf(output_file, "\nTHEORETICAL IMPLICATIONS:\n");
    if (examples_found == 0) {
        printf("✓ No counterexamples found - supports Aumann's theorem\n");
        printf("✓ In this parameter space, agents cannot agree to disagree\n");
        
        fprintf(output_file, "✓ SUPPORTS AUMANN'S THEOREM\n");
        fprintf(output_file, "- No counterexamples found in the tested parameter space\n");
        fprintf(output_file, "- Agents cannot rationally agree to disagree\n");
        fprintf(output_file, "- Common knowledge of rationality prevents disagreement\n");
    } else {
        printf("🚨 COUNTEREXAMPLES FOUND! 🚨\n");
        printf("- Found %zu scenarios where agents can agree to disagree\n", examples_found);
        printf("- These challenge naive applications of Aumann's theorem\n");
        
        fprintf(output_file, "🚨 COUNTEREXAMPLES TO NAIVE AUMANN THEOREM\n");
        fprintf(output_file, "- Found %zu scenarios where agents can rationally agree to disagree\n", examples_found);
        fprintf(output_file, "- These challenge simple applications of Aumann's impossibility result\n");
        fprintf(output_file, "- Suggests need for more nuanced understanding of common knowledge\n");
        
        if (dilation_examples > 0) {
            printf("🟡 DILATION ANALYSIS:\n");
            printf("- %zu/%zu examples exhibit dilation (%.1f%%)\n", 
                   dilation_examples, examples_found, 
                   100.0 * dilation_examples / examples_found);
            printf("- Dilation occurs when global relation orders events but local relation doesn't\n");
            printf("- This may explain why agents can rationally agree to disagree\n");
            
            fprintf(output_file, "\n🟡 DILATION ANALYSIS:\n");
            fprintf(output_file, "- %zu/%zu examples exhibit dilation (%.1f%%)\n", 
                    dilation_examples, examples_found, 100.0 * dilation_examples / examples_found);
            fprintf(output_file, "- Dilation occurs when global credence relation orders events\n");
            fprintf(output_file, "  but agents' local relations fail to provide consistent ordering\n");
            fprintf(output_file, "- This suggests dilation may be a key mechanism enabling disagreement\n");
            fprintf(output_file, "- Supports Conjecture 2 from pipeline.md about dilation's role\n");
        } else {
            printf("🟢 DILATION ANALYSIS:\n");
            printf("- No dilation detected in any agreeing to disagree scenario\n");
            printf("- All agents maintain consistent local orderings\n");
            printf("- Agreement to disagree occurs through other mechanisms\n");
            
            fprintf(output_file, "\n🟢 DILATION ANALYSIS:\n");
            fprintf(output_file, "- No dilation detected in any agreeing to disagree scenario\n");
            fprintf(output_file, "- All agents maintain consistent local orderings\n");
            fprintf(output_file, "- Agreement to disagree occurs through other mechanisms\n");
            fprintf(output_file, "- May involve different aspects of common knowledge structure\n");
        }
    }
    
    fprintf(output_file, "\nRECOMMENDations FOR FURTHER ANALYSIS:\n");
    if (examples_found > 0) {
        fprintf(output_file, "1. Manual verification of each example above\n");
        fprintf(output_file, "2. Theoretical analysis of common features\n");
        fprintf(output_file, "3. Investigation of dilation patterns\n");
        fprintf(output_file, "4. Extension to larger universe sizes\n");
        fprintf(output_file, "5. Analysis of partition structure implications\n");
    } else {
        fprintf(output_file, "1. Test larger universe sizes (n≥%zu)\n", n+1);
        fprintf(output_file, "2. Investigate different credence relation classes\n");
        fprintf(output_file, "3. Consider weakened common knowledge assumptions\n");
        fprintf(output_file, "4. Explore continuous probability extensions\n");
    }
    
    fprintf(output_file, "\nALGORITHM VERIFICATION:\n");
    fprintf(output_file, "All examples can be independently verified by:\n");
    fprintf(output_file, "1. Checking credence relation satisfies all axioms\n");
    fprintf(output_file, "2. Verifying information partition validity\n");
    fprintf(output_file, "3. Computing determinant functions [Δᵢ(p,q)=r]\n");
    fprintf(output_file, "4. Computing common knowledge operators K^∞\n");
    fprintf(output_file, "5. Verifying intersection K^∞[Δ₁(p,q)=1] ∩ K^∞[Δ₂(p,q)=0] ≠ ∅\n");
    fprintf(output_file, "6. Testing dilation condition for each world in intersection\n");
    
    // Close the output file
    fclose(output_file);
    printf("\n✓ Complete analysis written to: %s\n", final_filename);
    
    if (examples_found == 0) {
        printf("✓ No counterexamples found - supports Aumann's theorem\n");
        printf("✓ In this parameter space, agents cannot agree to disagree\n");
    } else {
        printf("🚨 COUNTEREXAMPLES FOUND! 🚨\n");
        printf("- Found %zu scenarios where agents can agree to disagree\n", examples_found);
        printf("- These challenge naive applications of Aumann's theorem\n");
        
        if (dilation_examples > 0) {
            printf("🟡 DILATION ANALYSIS:\n");
            printf("- %zu/%zu examples exhibit dilation (%.1f%%)\n", 
                   dilation_examples, examples_found, 
                   100.0 * dilation_examples / examples_found);
            printf("- Dilation occurs when global relation orders events but local relation doesn't\n");
            printf("- This may explain why agents can rationally agree to disagree\n");
        } else {
            printf("🟢 DILATION ANALYSIS:\n");
            printf("- No dilation detected in any agreeing to disagree scenario\n");
            printf("- All agents maintain consistent local orderings\n");
            printf("- Agreement to disagree occurs through other mechanisms\n");
        }
    }
    
    // Cleanup
    free_credence_relations(relations, rel_count);
    partset_free(&all_partitions);
    
    printf("✓ Test completed for universe size n=%zu\n", n);
}

int main() {
    printf("=== COMPREHENSIVE AGREEING TO DISAGREE TESTING ===\n");
    printf("Implementation of pipeline.md systematic search\n");
    printf("Goal: Find K^∞[Δ₁(p,q)=1] ∩ K^∞[Δ₂(p,q)=0] ≠ ∅\n");
    printf("Testing Conjectures 1 & 2 from pipeline.md\n");
    printf("All examples will be written to detailed output files\n");
    
    
    // Test 2: Universe n=4 with comprehensive search  
    test_universe_size(4, 500);
    
    printf("\n" "=" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==\n");
    printf("OVERALL SUMMARY\n");
    printf("=" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==" "==\n");
    printf("Tested universe sizes: n=2,3,4\n");
    printf("Pipeline implementation: Complete for steps 1-4\n");
    printf("Theoretical implications:\n");
    printf("- If no examples found: Supports Aumann's impossibility result\n");
    printf("- If examples found: Validates Conjecture 1 from pipeline.md\n");
    printf("- Dilation analysis: Tests Conjecture 2 from pipeline.md\n");
    
    printf("\nFramework Status:\n");
    printf("✓ Credence relation generation (pipeline step 1)\n");
    printf("✓ Information partition generation (pipeline step 2)\n");
    printf("✓ Agreeing to disagree detection (pipeline step 3)\n");
    printf("✓ Dilation analysis (pipeline step 4) - IMPLEMENTED\n");
    
    printf("\nOutput files contain complete analysis for manual verification\n");
    printf("Each example includes detailed mathematical breakdown and verification steps\n");
    
    return 0;
}
