#include "postgres.h"
#include "sequences.h"
#include "fmgr.h"
#include "common.h"
#include "funcapi.h"
#include "catalog/namespace.h"
#include "miscadmin.h"
#include <string.h>
#include <common/hashfn.h>

PG_FUNCTION_INFO_V1(kmer_in);
PG_FUNCTION_INFO_V1(kmer_out);
PG_FUNCTION_INFO_V1(kmer_length);
PG_FUNCTION_INFO_V1(starts_with);
PG_FUNCTION_INFO_V1(generate_kmers);
PG_FUNCTION_INFO_V1(contains);
PG_FUNCTION_INFO_V1(kmer_hash);

static uint8 encode_char(char c) {
    switch (toupper(c)) {
        case 'A': return 0;
        case 'C': return 1;
        case 'G': return 2;
        case 'T': return 3;
        default: ereport(ERROR, (errmsg("invalid DNA character in kmer: %c", c)));
    }
}

static uint64 encode_kmer(const char *s) {
    uint64 val = 0;
    for (int i = 0; s[i]; i++) {
        val = (val << 2) | encode_char(s[i]);
    }
    return val;
}

static void decode_kmer(uint64 val, int len, char *out) {
    for (int i = len -1; i >=0; i--) {
        uint8 bits = val & 3;
        out[i] = "ACGT"[bits];
        val >>= 2;
    }
    out[len] = '\0';
}

static Kmer* build_kmer(const char *s) {
    uint64 val;
    int len;
    Kmer *res;

    normalize_dna((char *) s);
    len = strlen(s);
    if (len == 0 || len > 32) {
        ereport(ERROR, (errmsg("Invalid kmer length")));
    }
    val = encode_kmer(s);
    res = (Kmer *) palloc(sizeof(Kmer));
    res->len = len;
    res->value = val;
    return res;
}

Datum kmer_in(PG_FUNCTION_ARGS) {
    int len;
    uint64 val;
    Kmer *res;
    char *input = PG_GETARG_CSTRING(0);
    normalize_dna(input);
    len = strlen(input);
    if (len == 0) {
        ereport(ERROR, (errmsg("kmer cannot be empty")));
    }
    if (len > 32) {
        ereport(ERROR, (errmsg("kmer length exceeds maximum of 32")));
    }
    val = encode_kmer(input);
    res = (Kmer *) palloc(sizeof(Kmer));
    res->len = len;
    res->value = val;
    PG_RETURN_POINTER(res);
}

Datum kmer_out(PG_FUNCTION_ARGS) {
    Kmer *kmer = (Kmer *) PG_GETARG_POINTER(0);
    char *out = (char *) palloc(kmer->len + 1);
    decode_kmer(kmer->value, kmer->len, out);
    PG_RETURN_CSTRING(out);
}

Datum kmer_length(PG_FUNCTION_ARGS) {
    Kmer *kmer = (Kmer *) PG_GETARG_POINTER(0);
    PG_RETURN_INT32(kmer->len);
}

Datum starts_with(PG_FUNCTION_ARGS) {
    bool result;
    char *kmer1_data;
    char *kmer2_data;
    Kmer *kmer1 = (Kmer *) PG_GETARG_POINTER(0);
    Kmer *kmer2 = (Kmer *) PG_GETARG_POINTER(1);
    if (kmer2->len > kmer1->len) PG_RETURN_BOOL(false);
    kmer1_data = (char *) palloc(kmer1->len + 1);
    kmer2_data = (char *) palloc(kmer2->len + 1);
    decode_kmer(kmer1->value, kmer1->len, kmer1_data);
    decode_kmer(kmer2->value, kmer2->len, kmer2_data);
    result = true;
    for (int i = 0; i < kmer2->len; i++) {
        if (kmer1_data[i] != kmer2_data[i]) {
            result = false;
        }
    }
    pfree(kmer1_data);
    pfree(kmer2_data);
    PG_RETURN_BOOL(result);
}

Datum generate_kmers(PG_FUNCTION_ARGS) {
   FuncCallContext *funcctx;
   MemoryContext oldcontext;

   if (SRF_IS_FIRSTCALL()){
    DNA *dna;
    char *seq;
    int k, n;

    funcctx = SRF_FIRSTCALL_INIT();
    oldcontext = MemoryContextSwitchTo(funcctx->multi_call_memory_ctx);

    dna = (DNA *) PG_GETARG_POINTER(0);
    seq = pstrdup(dna->data);
    k = PG_GETARG_INT32(1);
    n = dna->length;

    funcctx->user_fctx = seq;
    funcctx->max_calls = (k > 0 && n >= k) ? (n - k + 1) : 0;
    MemoryContextSwitchTo(oldcontext);
   }

    {
    int i;
    char *seq;
    int k;
    funcctx = SRF_PERCALL_SETUP();

    seq = (char *) funcctx->user_fctx;
    k = PG_GETARG_INT32(1);
    i = funcctx->call_cntr;

    if (i < funcctx->max_calls) {
        Kmer *res;
        char sub[33];
        memcpy(sub, seq + i, k);
        sub[k] = '\0';

        res = build_kmer(sub);
        SRF_RETURN_NEXT(funcctx, PointerGetDatum(res));
    }

    SRF_RETURN_DONE(funcctx);
    }
}

Datum contains(PG_FUNCTION_ARGS) {
    Qkmer *pattern_qkmer = (Qkmer *) PG_GETARG_POINTER(0);
    Kmer  *kmer          = (Kmer *)  PG_GETARG_POINTER(1);
    char  *data;

    /* longueurs différentes => impossible de matcher */
    if (kmer->len != pattern_qkmer->length)
        PG_RETURN_BOOL(false);

    /* +1 pour le '\0' */
    data = (char *) palloc(kmer->len + 1);
    decode_kmer(kmer->value, kmer->len, data);

    for (int i = 0; i < kmer->len; i++) {
        char dk = data[i];
        char pk = pattern_qkmer->data[i];

        switch (pk) {
            case 'N':
                /* n'importe quelle base */
                break;

            case 'R': /* A ou G */
                if (dk == 'A' || dk == 'G')
                    break;
                pfree(data);
                PG_RETURN_BOOL(false);

            case 'Y': /* C ou T */
                if (dk == 'C' || dk == 'T')
                    break;
                pfree(data);
                PG_RETURN_BOOL(false);

            default:  /* caractère précis (A,C,G,T) */
                if (dk == pk)
                    break;
                pfree(data);
                PG_RETURN_BOOL(false);
        }
    }

    pfree(data);
    PG_RETURN_BOOL(true);
}


Datum kmer_hash(PG_FUNCTION_ARGS) {
    Kmer *kmer = (Kmer *) PG_GETARG_POINTER(0);
    int hash;
    char* data;
    data = (char *) palloc(kmer->len + 1);
    decode_kmer(kmer->value, kmer->len, data);
    hash = hash_any((unsigned char *) data, kmer->len);
    pfree(data);
    PG_RETURN_INT32(hash);
}


