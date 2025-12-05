/*
 * dna.c
 *
 * Implementation of the custom PostgreSQL type "dna".
 * The type stores a normalized (uppercase) ACGT-only DNA sequence.
 *
 * Internal layout (varlena):
 *   [4 bytes varlena header]
 *   [int32 length]
 *   [char data[length + 1]]   -- null-terminated for convenience
 */

#include "postgres.h"
#include "fmgr.h"
#include "access/htup_details.h"
#include "sequences.h"   /* normalization helpers */
#include "common.h"      /* validation helpers */

PG_MODULE_MAGIC;

/* SQL-callable function declarations */
PG_FUNCTION_INFO_V1(dna_in);
PG_FUNCTION_INFO_V1(dna_out);
PG_FUNCTION_INFO_V1(dna_length);
PG_FUNCTION_INFO_V1(dna_complement);
PG_FUNCTION_INFO_V1(dna_reverse);
PG_FUNCTION_INFO_V1(dna_reverse_complement);
PG_FUNCTION_INFO_V1(dna_gc_content);


/*
 * dna_in(text) → dna
 *
 * Input function for the DNA type.
 * PostgreSQL calls this when a literal such as 'ACGT'::dna is parsed.
 *
 * Steps:
 *   - normalize to uppercase
 *   - ensure every character is a valid DNA base (A/C/G/T)
 *   - allocate a varlena structure
 *   - store validated sequence
 *
 * Errors:
 *   - any invalid character raises ereport(ERROR)
 */
Datum dna_in(PG_FUNCTION_ARGS) {
    int32 len;
    DNA *res;
    char *input = PG_GETARG_CSTRING(0);

    /* Normalize the sequence (uppercase, remove spaces etc.) */
    normalize_dna(input);

    /* Validate the characters strictly */
    for (char *p = input; *p; p++) {
        if (!is_valid_dna_char(*p)) {
            ereport(ERROR, (errmsg("invalid DNA character: %c", *p)));
        }
    }

    len = strlen(input);

    /*
     * Allocate varlena object:
     * VARHDRSZ = size of PostgreSQL varlena header (4 bytes)
     * We store: int32 length + sequence data + '\0'
     */
    res = (DNA *) palloc(VARHDRSZ + sizeof(int32) + len + 1);
    SET_VARSIZE(res, VARHDRSZ + sizeof(int32) + len + 1);

    res->length = len;
    memcpy(res->data, input, len + 1);  /* includes '\0' */

    PG_RETURN_POINTER(res);
}


/*
 * dna_out(dna) → text
 *
 * Output function for the custom type.
 * PostgreSQL uses this to display values in SELECT.
 *
 * Important:
 *   - Always return a *freshly allocated* C-string via CStringGetDatum.
 *   - Using psprintf ensures PostgreSQL-owned memory.
 */
Datum dna_out(PG_FUNCTION_ARGS) {
    DNA *dna = (DNA *) PG_GETARG_POINTER(0);
    return CStringGetDatum(psprintf("%s", dna->data));
}


/*
 * dna_length(dna) → int
 *
 * Returns the stored sequence length.
 * Very cheap: simply returns DNA.length without scanning.
 */
Datum dna_length(PG_FUNCTION_ARGS) {
    DNA *dna = (DNA *) PG_GETARG_POINTER(0);
    PG_RETURN_INT32(dna->length);
}


/*
 * dna_complement(dna) → dna
 *
 * Returns the nucleotide complement:
 *   A ↔ T
 *   C ↔ G
 *
 * Notes:
 *   - Sequence order is preserved.
 *   - Keeps the same length.
 */
Datum dna_complement(PG_FUNCTION_ARGS) {
    DNA *dna = (DNA *) PG_GETARG_POINTER(0);
    DNA *result;
    int32 len = dna->length;
    char *complement_data;

    result = (DNA *) palloc(VARHDRSZ + sizeof(int32) + len + 1);
    SET_VARSIZE(result, VARHDRSZ + sizeof(int32) + len + 1);
    result->length = len;

    complement_data = result->data;

    for (int i = 0; i < len; i++) {
        switch (dna->data[i]) {
            case 'A': complement_data[i] = 'T'; break;
            case 'T': complement_data[i] = 'A'; break;
            case 'C': complement_data[i] = 'G'; break;
            case 'G': complement_data[i] = 'C'; break;
            default:
                /* Should never happen: input validated at dna_in() */
                ereport(ERROR, (errmsg("invalid DNA character: %c", dna->data[i])));
        }
    }
    complement_data[len] = '\0';

    PG_RETURN_POINTER(result);
}


/*
 * dna_reverse(dna) → dna
 *
 * Produces the reverse sequence.
 * Example: ACGT → TGCA
 *
 * Implementation:
 *   - simple index mirroring: new[i] = old[len-1-i]
 */
Datum dna_reverse(PG_FUNCTION_ARGS) {
    DNA *dna = (DNA *) PG_GETARG_POINTER(0);
    DNA *result;
    int32 len = dna->length;
    char *reverse_data;

    result = (DNA *) palloc(VARHDRSZ + sizeof(int32) + len + 1);
    SET_VARSIZE(result, VARHDRSZ + sizeof(int32) + len + 1);
    result->length = len;

    reverse_data = result->data;

    for (int i = 0; i < len; i++) {
        reverse_data[i] = dna->data[len - 1 - i];
    }
    reverse_data[len] = '\0';

    PG_RETURN_POINTER(result);
}


/*
 * dna_reverse_complement(dna) → dna
 *
 * Combines reverse() and complement() in a single pass.
 * This is a common operation in genomics.
 *
 * Example:
 *   ACGT → reverse = TGCA → complement = ACGT
 */
Datum dna_reverse_complement(PG_FUNCTION_ARGS) {
    DNA *dna = (DNA *) PG_GETARG_POINTER(0);
    DNA *result;
    int32 len = dna->length;
    char *revcomp_data;

    result = (DNA *) palloc(VARHDRSZ + sizeof(int32) + len + 1);
    SET_VARSIZE(result, VARHDRSZ + sizeof(int32) + len + 1);
    result->length = len;

    revcomp_data = result->data;

    for (int i = 0; i < len; i++) {
        char base = dna->data[len - 1 - i];
        switch (base) {
            case 'A': revcomp_data[i] = 'T'; break;
            case 'T': revcomp_data[i] = 'A'; break;
            case 'C': revcomp_data[i] = 'G'; break;
            case 'G': revcomp_data[i] = 'C'; break;
            default:
                ereport(ERROR, (errmsg("invalid DNA character: %c", base)));
        }
    }
    revcomp_data[len] = '\0';

    PG_RETURN_POINTER(result);
}


/*
 * dna_gc_content(dna) → float8
 *
 * Computes GC percentage:
 *   (# of G or C bases) / (sequence length) * 100
 *
 * Edge case:
 *   - empty string returns 0.0 (avoid division by zero)
 */
Datum dna_gc_content(PG_FUNCTION_ARGS) {
    DNA *dna = (DNA *) PG_GETARG_POINTER(0);
    int32 len = dna->length;
    int32 gc_count = 0;
    float8 gc_percent;

    if (len == 0) {
        PG_RETURN_FLOAT8(0.0);
    }

    for (int i = 0; i < len; i++) {
        if (dna->data[i] == 'G' || dna->data[i] == 'C') {
            gc_count++;
        }
    }

    gc_percent = (float8)gc_count / (float8)len * 100.0;
    PG_RETURN_FLOAT8(gc_percent);
}




