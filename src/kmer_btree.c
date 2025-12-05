/**
 * kmer_btree.c
 *
 * B-tree support functions for the Kmer type.
 *
 * These functions are used by PostgreSQL when:
 *   - building a B-tree index on column type kmer
 *   - evaluating ORDER BY kmer
 *   - executing comparisons (<, <=, =, >=, >)
 *
 * Kmers are stored internally as:
 *   struct Kmer {
 *       int   len;      // length in bases
 *       uint64 value;   // compact 2-bit-per-base encoding
 *   }
 *
 * The B-tree opclass uses ONLY the 64-bit encoded value for ordering.
 * This implies lexicographic ordering *in the encoded space*, not the textual space.
 *
 */

#include <postgres.h>
#include "sequences.h"
#include "fmgr.h"
#include <string.h>
#include <common/hashfn.h>

PG_FUNCTION_INFO_V1(kmer_equals);
PG_FUNCTION_INFO_V1(kmer_ge);
PG_FUNCTION_INFO_V1(kmer_le);
PG_FUNCTION_INFO_V1(kmer_gt);
PG_FUNCTION_INFO_V1(kmer_lt);
PG_FUNCTION_INFO_V1(kmer_val_cmp);


/*
 * compare_kmers_internal
 *
 * Core comparison: returns:
 *   -1  if kmer1 < kmer2
 *    0  if equal
 *    1  if kmer1 > kmer2
 *
 * Ordering is based exclusively on the compacted uint64 "value" field.
 * This is fast, branch-light, and consistent with how encode_kmer()
 * maps A,C,G,T to 0,1,2,3 respectively.
 */
static int compare_kmers_internal(Kmer *kmer1, Kmer *kmer2) {
    if (kmer1->value < kmer2->value) return -1;
    else if (kmer1->value > kmer2->value) return 1;
    return 0;
}


/*
 * kmer_val_cmp
 *
 * "comparison function" used by the B-tree operator class.
 * PostgreSQL calls this when sorting, indexing, or evaluating ORDER BY.
 */
Datum kmer_val_cmp(PG_FUNCTION_ARGS) {
    Kmer *kmer1 = (Kmer *) PG_GETARG_POINTER(0);
    Kmer *kmer2 = (Kmer *) PG_GETARG_POINTER(1);
    int result = compare_kmers_internal(kmer1, kmer2);
    PG_RETURN_INT32(result);
}


/*
 * kmer_equals
 *
 * SQL operator "=" for kmers.
 * We require BOTH:
 *   - same length
 *   - same encoded value
 *
 * This ensures true semantic equality.
 */
Datum kmer_equals(PG_FUNCTION_ARGS) {
    Kmer *kmer1 = (Kmer *) PG_GETARG_POINTER(0);
    Kmer *kmer2 = (Kmer *) PG_GETARG_POINTER(1);
    bool result = (kmer1->len == kmer2->len) && (kmer1->value == kmer2->value);
    PG_RETURN_BOOL(result);
}


/*
 * kmer_ge : ">="
 *
 * Return true if kmer1 >= kmer2.
 */
Datum kmer_ge(PG_FUNCTION_ARGS) {
    Kmer *kmer1 = (Kmer *) PG_GETARG_POINTER(0);
    Kmer *kmer2 = (Kmer *) PG_GETARG_POINTER(1);

    int cmp = compare_kmers_internal(kmer1, kmer2);
    PG_RETURN_BOOL(cmp == 0 || cmp == 1);
}


/*
 * kmer_gt : ">"
 *
 * Strict greater-than.
 */
Datum kmer_gt(PG_FUNCTION_ARGS) {
    Kmer *kmer1 = (Kmer *) PG_GETARG_POINTER(0);
    Kmer *kmer2 = (Kmer *) PG_GETARG_POINTER(1);

    PG_RETURN_BOOL(compare_kmers_internal(kmer1, kmer2) == 1);
}


/*
 * kmer_le : "<="
 *
 * Return true if kmer1 <= kmer2.
 */
Datum kmer_le(PG_FUNCTION_ARGS) {
    Kmer *kmer1 = (Kmer *) PG_GETARG_POINTER(0);
    Kmer *kmer2 = (Kmer *) PG_GETARG_POINTER(1);
    int cmp = compare_kmers_internal(kmer1, kmer2);

    PG_RETURN_BOOL(cmp == 0 || cmp == -1);
}


/*
 * kmer_lt : "<"
 *
 * Strict less-than.
 */
Datum kmer_lt(PG_FUNCTION_ARGS) {
    Kmer *kmer1 = (Kmer *) PG_GETARG_POINTER(0);
    Kmer *kmer2 = (Kmer *) PG_GETARG_POINTER(1);
    int cmp = compare_kmers_internal(kmer1, kmer2);

    PG_RETURN_BOOL(cmp == -1);
}


