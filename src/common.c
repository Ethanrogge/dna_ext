#include "postgres.h"
#include "fmgr.h"
#include <ctype.h>
#include <string.h>
#include "common.h"

// Validation ADN
bool is_valid_dna_char(char c) {
    c = toupper(c);
    return (c == 'A' || c == 'C' || c == 'G' || c == 'T');
}

// Conversion lowercase to uppercase
void normalize_dna(char *s) {
    for (; *s; s++) {
        *s = toupper(*s);
    }
}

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

