/*
 * qkmer.c
 *
 * Implementation of the Qkmer type (IUPAC-encoded query k-mers).
 *
 * A Qkmer behaves like a k-mer but may contain ambiguity codes:
 *    A, C, G, T : exact match
 *    N          : matches any base
 *    R          : matches A or G
 *    Y          : matches C or T
 *
 *
 * Storage layout:
 *   struct Qkmer {
 *       int   length;
 *       char  data[33];  // max 32 chars + terminator
 *   }
 */

#include "postgres.h"
#include "sequences.h"
#include "fmgr.h"
#include "common.h"

PG_FUNCTION_INFO_V1(qkmer_in);
PG_FUNCTION_INFO_V1(qkmer_out);
PG_FUNCTION_INFO_V1(qkmer_length);


/*
 * is_valid_iupac(c)
 *
 * Returns true if the given character is a supported IUPAC symbol.
 *
 * Accepted codes:
 *   A, C, G, T     exact match
 *   N              matches any base (wildcard)
 *   R              matches A or G
 *   Y              matches C or T
 */
bool is_valid_iupac(char c) {
    c = toupper(c);
    return strchr("ACGTNRY", c) != NULL;
}


/*
 * qkmer_in(text) → qkmer
 *
 * Input function called by PostgreSQL when a literal such as:
 *      'ANGTA'::qkmer
 * is parsed.
 *
 * Steps:
 *   - normalize the string (uppercase, remove illegal whitespace)
 *   - validate each character using IUPAC rules
 *   - allocate a Qkmer structure
 *   - store the sequence in Qkmer.data
 */
Datum qkmer_in(PG_FUNCTION_ARGS) {
    char *str = PG_GETARG_CSTRING(0);
    int len;
    Qkmer *res;

    /* Normalize (uppercase etc.) using the project's utility function */
    normalize_dna(str);

    len = strlen(str);
    if (len == 0 || len > 32) {
        ereport(ERROR,
            (errmsg("Invalid qkmer length (must be between 1 and 32)")));
    }

    /* Validate each character using allowed IUPAC codes */
    for (int i = 0; i < len; i++) {
        if (!is_valid_iupac(str[i])) {
            ereport(ERROR,
                (errmsg("Invalid character in qkmer: %c", str[i])));
        }
    }

    /* Allocate a fixed-size structure */
    res = palloc(sizeof(Qkmer));
    res->length = len;

    /*
     * Copy string (safe since Qkmer.data has room for 32 chars + '\0').
     * A terminating null byte is required for easy string operations.
     */
    strcpy(res->data, str);

    PG_RETURN_POINTER(res);
}


/*
 * qkmer_out(qkmer) → text
 *
 * Output function used by PostgreSQL when printing values.
 * This must return a newly allocated C-string.
 */
Datum qkmer_out(PG_FUNCTION_ARGS) {
    Qkmer *q = (Qkmer *) PG_GETARG_POINTER(0);
    return CStringGetDatum(psprintf("%s", q->data));
}


/*
 * qkmer_length(qkmer) → int
 *
 * Simple accessor returning the number of characters.
 */
Datum qkmer_length(PG_FUNCTION_ARGS) {
    Qkmer *q = (Qkmer *) PG_GETARG_POINTER(0);
    PG_RETURN_INT32(q->length);
}

