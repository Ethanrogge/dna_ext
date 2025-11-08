#include "postgres.h"
#include "sequences.h"
#include "fmgr.h"
#include "common.h"

PG_FUNCTION_INFO_V1(qkmer_in);
PG_FUNCTION_INFO_V1(qkmer_out);
PG_FUNCTION_INFO_V1(qkmer_length);

bool  is_valid_iupac(char c) {
    c = toupper(c);
    return strchr("ACGTNRY", c) != NULL;
}

Datum qkmer_in(PG_FUNCTION_ARGS) {
    char *str = PG_GETARG_CSTRING(0);
    int len;
    Qkmer *res;
    normalize_dna(str);
    len = strlen(str);

    if (len == 0 || len > 32) {
        ereport(ERROR, (errmsg("Invalid kmer length")));
    }

    for (int i = 0; i < len; i++) {
        if (!is_valid_iupac(str[i])) {
            ereport(ERROR, (errmsg("Invalid character in kmer")));
        }
    }

    res = palloc(sizeof(Qkmer));
    res->length = len;
    strcpy (res->data, str);
    PG_RETURN_POINTER(res);
}

Datum qkmer_out(PG_FUNCTION_ARGS) {
    Qkmer *q = (Qkmer *) PG_GETARG_POINTER(0);
    PG_RETURN_CSTRING(psprintf("%s", q->data));
}

Datum qkmer_length(PG_FUNCTION_ARGS) {
    Qkmer *q = (Qkmer *) PG_GETARG_POINTER(0);
    PG_RETURN_INT32(q->length);
}
