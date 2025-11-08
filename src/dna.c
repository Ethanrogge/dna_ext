#include "postgres.h"
#include "fmgr.h"
#include "access/htup_details.h"
#include "sequences.h"
#include "common.h"

PG_MODULE_MAGIC;

PG_FUNCTION_INFO_V1(dna_in);
PG_FUNCTION_INFO_V1(dna_out);
PG_FUNCTION_INFO_V1(dna_length);

Datum dna_in(PG_FUNCTION_ARGS) {
    int32 len;
    DNA *res;
    char *input = PG_GETARG_CSTRING(0);
    normalize_dna(input);
    for (char *p = input; *p; p++) {
        if (!is_valid_dna_char(*p)) {
            ereport(ERROR, (errmsg("invalid DNA character: %c", *p)));
        }
    }
    len = strlen(input);
    res = (DNA *) palloc(VARHDRSZ + sizeof(int32) + len + 1);
    SET_VARSIZE(res, VARHDRSZ + sizeof(int32) + len + 1);
    res->length = len;
    memcpy(res->data, input, len + 1);
    PG_RETURN_POINTER(res);
}

Datum dna_out(PG_FUNCTION_ARGS) {
    DNA *dna = (DNA *) PG_GETARG_POINTER(0);
    return CStringGetDatum(psprintf("%s", dna->data));
}

Datum dna_length(PG_FUNCTION_ARGS) {
    DNA *dna = (DNA *) PG_GETARG_POINTER(0);
    PG_RETURN_INT32(dna->length);
}


