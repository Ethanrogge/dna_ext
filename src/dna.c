#include "postgres.h"
#include "fmgr.h"
#include "access/htup_details.h"
#include "sequences.h"
#include "common.h"

PG_MODULE_MAGIC;

PG_FUNCTION_INFO_V1(dna_in);
PG_FUNCTION_INFO_V1(dna_out);
PG_FUNCTION_INFO_V1(dna_length);
PG_FUNCTION_INFO_V1(dna_complement);
PG_FUNCTION_INFO_V1(dna_reverse);
PG_FUNCTION_INFO_V1(dna_reverse_complement);
PG_FUNCTION_INFO_V1(dna_gc_content);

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
                ereport(ERROR, (errmsg("invalid DNA character: %c", dna->data[i])));
        }
    }
    complement_data[len] = '\0';
    
    PG_RETURN_POINTER(result);
}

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




