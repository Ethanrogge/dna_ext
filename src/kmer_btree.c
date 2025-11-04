/**
 * Btree functions for the Kmer type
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

static int compare_kmers_internal(Kmer *kmer1, Kmer *kmer2) {
    if (kmer1->value < kmer2->value) return -1;
    else if (kmer1->value > kmer2->value) return 1;
    return 0;
}

Datum kmer_val_cmp(PG_FUNCTION_ARGS) {
    Kmer *kmer1 = (Kmer *) PG_GETARG_POINTER(0);
    Kmer *kmer2 = (Kmer *) PG_GETARG_POINTER(1);
    int result = compare_kmers_internal(kmer1, kmer2);
    PG_RETURN_INT32(result);
}

Datum kmer_equals(PG_FUNCTION_ARGS) {
    Kmer *kmer1 = (Kmer *) PG_GETARG_POINTER(0);
    Kmer *kmer2 = (Kmer *) PG_GETARG_POINTER(1);
    bool result = (kmer1->len == kmer2->len) && (kmer1->value == kmer2->value);
    PG_RETURN_BOOL(result);
}

Datum kmer_ge(PG_FUNCTION_ARGS) {
    Kmer *kmer1 = (Kmer *) PG_GETARG_POINTER(0);
    Kmer *kmer2 = (Kmer *) PG_GETARG_POINTER(1);
    if ((compare_kmers_internal(kmer1, kmer2) == 0) || (compare_kmers_internal(kmer1, kmer2) == 1)) PG_RETURN_BOOL(true);
    PG_RETURN_BOOL(false);
}

Datum kmer_gt(PG_FUNCTION_ARGS) {
    Kmer *kmer1 = (Kmer *) PG_GETARG_POINTER(0);
    Kmer *kmer2 = (Kmer *) PG_GETARG_POINTER(1);
    if (compare_kmers_internal(kmer1, kmer2) == 1) PG_RETURN_BOOL(true);
    PG_RETURN_BOOL(false);
}

Datum kmer_le(PG_FUNCTION_ARGS) {
    Kmer *kmer1 = (Kmer *) PG_GETARG_POINTER(0);
    Kmer *kmer2 = (Kmer *) PG_GETARG_POINTER(1);
    int cmp = compare_kmers_internal(kmer1, kmer2);

    if (cmp == 0 || cmp == -1)
        PG_RETURN_BOOL(true);
    PG_RETURN_BOOL(false);
}

Datum kmer_lt(PG_FUNCTION_ARGS) {
    Kmer *kmer1 = (Kmer *) PG_GETARG_POINTER(0);
    Kmer *kmer2 = (Kmer *) PG_GETARG_POINTER(1);
    int cmp = compare_kmers_internal(kmer1, kmer2);

    if (cmp == -1)
        PG_RETURN_BOOL(true);
    PG_RETURN_BOOL(false);
}


