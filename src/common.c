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

