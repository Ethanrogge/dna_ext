#include "postgres.h"
#include "fmgr.h"
#include "access/spgist.h"
#include "utils/builtins.h"
#include "utils/elog.h"
#include "utils/varlena.h"
#include "access/stratnum.h"
#include "catalog/pg_type.h"
#include <ctype.h>
#include <stdio.h>

#include "common.h"
#include "sequences.h"

PG_FUNCTION_INFO_V1(spgist_kmer_config);
PG_FUNCTION_INFO_V1(spgist_kmer_choose);
PG_FUNCTION_INFO_V1(spgist_kmer_picksplit);
PG_FUNCTION_INFO_V1(spgist_kmer_inner_consistent);
PG_FUNCTION_INFO_V1(spgist_kmer_leaf_consistent);

/*
 * Mapping of base to child node number
 * 0 = A, 1 = C, 2 = G, 3 = T
 */
static inline int
base_to_child(uint8 b)
{
    return (int) b;
}

/*
 *Retrieve the base at position 'pos' from kmer 'k'.
 * pos go to 0 to len-1.
 */
static inline uint8
kmer_base_at(const Kmer *k, int pos)
{
    uint64 v = k->value;
    int    shift = 2 * (k->len - pos - 1);

    return (v >> shift) & 0x3;
}

/*
 * Mask for IUPAC character
 * using for request qkmer @> kmer.
 */
static inline uint8
iupac_mask_char(char p)
{
    switch (toupper((unsigned char)p))
    {
        case 'A': return 1 << 0;
        case 'C': return 1 << 1;
        case 'G': return 1 << 2;
        case 'T': return 1 << 3;
        case 'R': return (1 << 0) | (1 << 2);              /* A or G  */
        case 'Y': return (1 << 1) | (1 << 3);              /* C or T  */
        case 'N': return (1 << 0) | (1 << 1) | (1 << 2) | (1 << 3); /* any base */
        default:
            ereport(ERROR,
                    (errmsg("invalid IUPAC character in kmer: %c", p)));
    }
}

/*
 * Configuration: the kmer type is stored directly in the leaves,
 * no prefix or label types.
 */
Datum
spgist_kmer_config(PG_FUNCTION_ARGS)
{
    spgConfigIn  *cfgin  = (spgConfigIn *) PG_GETARG_POINTER(0);
    spgConfigOut *cfgout = (spgConfigOut *) PG_GETARG_POINTER(1);

    cfgout->prefixType     = VOIDOID;
    cfgout->labelType      = VOIDOID;
    cfgout->canReturnData  = true;          /* Index-only scan possible */
    cfgout->longValuesOK   = false;
    cfgout->leafType       = cfgin->attType;/* kmer */

    PG_RETURN_VOID();
}

/*
 * Selection of the child node for a given kmer.
 * We only cut at the base at the 'depth' position (in->level).
 */
Datum
spgist_kmer_choose(PG_FUNCTION_ARGS)
{
    spgChooseIn  *in  = (spgChooseIn *) PG_GETARG_POINTER(0);
    spgChooseOut *out = (spgChooseOut *) PG_GETARG_POINTER(1);
    int depth = in->level;
    const Kmer *kmer = (const Kmer *) DatumGetPointer(in->datum);

    if (in->allTheSame)
    {
        out->resultType = spgMatchNode;
        out->result.matchNode.nodeN    = 0;
        out->result.matchNode.levelAdd = 1;
        out->result.matchNode.restDatum = in->datum;
        PG_RETURN_VOID();
    }

    out->resultType = spgMatchNode;
    if (depth < kmer->len)
        out->result.matchNode.nodeN = kmer_base_at(kmer, depth);
    else
        out->result.matchNode.nodeN = 0;

    out->result.matchNode.levelAdd  = 0;
    out->result.matchNode.restDatum = in->datum;
    PG_RETURN_VOID();
}

/*
 * picksplit : during a page split, the k-mers are distributed
 * to the child nodes according to the base at position 'depth'.
 */
Datum
spgist_kmer_picksplit(PG_FUNCTION_ARGS)
{
    spgPickSplitIn  *in  = (spgPickSplitIn *) PG_GETARG_POINTER(0);
    spgPickSplitOut *out = (spgPickSplitOut *) PG_GETARG_POINTER(1);

    const int nNodes = 4;       /* A,C,G,T */
    int       depth  = in->level;

    out->nNodes          = nNodes;
    out->nodeLabels      = NULL;    /* no labels */
    out->mapTuplesToNodes = (int *)   palloc(sizeof(int)   * in->nTuples);
    out->leafTupleDatums  = (Datum *) palloc(sizeof(Datum) * in->nTuples);

    for (int i = 0; i < in->nTuples; i++)
    {
        const Kmer *kmer = (const Kmer *) DatumGetPointer(in->datums[i]);
        int         child;

        if (depth < kmer->len)
            child = base_to_child(kmer_base_at(kmer, depth));
        else
            child = 0;

        out->mapTuplesToNodes[i] = child;
        out->leafTupleDatums[i]  = in->datums[i];
    }

    PG_RETURN_VOID();
}

/*
 * inner_consistent : from the query conditions, determine wich
 * children need to be explored
 * 
 * strat = 1 : kmer = value
 * strat = 2 : kmer ^@ value (préfixe)
 * strat = 3 : qkmer @> kmer (pattern IUPAC)
 */
Datum
spgist_kmer_inner_consistent(PG_FUNCTION_ARGS)
{
    spgInnerConsistentIn  *in  = (spgInnerConsistentIn *) PG_GETARG_POINTER(0);
    spgInnerConsistentOut *out = (spgInnerConsistentOut *) PG_GETARG_POINTER(1);
    int   depth = in->level;
    uint8 mask  = 0x0F;  /* A,C,G,T */

    out->nNodes      = 0;
    out->nodeNumbers = (int *) palloc(sizeof(int) * 4);
    out->levelAdds   = NULL; /* per default: 0 for all */

    /* Calaculation of the mask based on the conditions.:
       - if the condition does not constrain the 'depth' position, the mask is not modified
       - Sinon, we restrain the mask */
    for (int i = 0; i < in->nkeys && mask; i++)
    {
        StrategyNumber strat   = in->scankeys[i].sk_strategy;
        Datum          qdatum  = in->scankeys[i].sk_argument;

        if (strat == 1) /* '=' exact */
        {
            const Kmer *q = (const Kmer *) DatumGetPointer(qdatum);
            if (q != NULL && depth < q->len)
                mask &= (1 << kmer_base_at(q, depth));
            /* otherwise: no constraint at this depth */
        }
        else if (strat == 2) /* '^@' prefixe */
        {
            const Kmer *pref = (const Kmer *) DatumGetPointer(qdatum);
            if (pref != NULL && depth < pref->len)
                mask &= (1 << kmer_base_at(pref, depth));
            /* otherwise: no constraint */
        }
        else if (strat == 3) /* '@>' motif IUPAC */
        {
            const Qkmer *pat = (const Qkmer *) DatumGetPointer(qdatum);
            if (pat != NULL && depth < pat->length)
                mask &= iupac_mask_char(pat->data[depth]);
            /* otherwise: no constraint */
        }
        else
        {
            /* unsupported opetator => no match */
            mask = 0;
        }
    }

    if (in->allTheSame)
    {
        if (mask)
        {
            out->nNodes = in->nNodes;
            out->nodeNumbers = (int *) palloc(sizeof(int) * out->nNodes);
            out->levelAdds = (int *) palloc(sizeof(int) * out->nNodes);

            for (int i = 0; i < out->nNodes; i++)
            {
                out->nodeNumbers[i] = i;
                out->levelAdds[i] = 1;
            }
        }
        else
        {
            out->nNodes = 0;
            out->nodeNumbers = NULL;
            out->levelAdds = NULL;
        }
        PG_RETURN_VOID();
    }

    /* normal case: explore the children indicated by the mask */
    for (int child = 0; child < 4; child++)
        if (mask & (1 << child))
            out->nodeNumbers[out->nNodes++] = child;

    if (out->nNodes == 0)
    {
        pfree(out->nodeNumbers);
        out->nodeNumbers = NULL;
    }

    PG_RETURN_VOID();
}

/*
 * leaf_consistent: checks if the value stored in the leaf
 * satisfies the query conditions.
 */
Datum
spgist_kmer_leaf_consistent(PG_FUNCTION_ARGS)
{
    spgLeafConsistentIn  *in  = (spgLeafConsistentIn  *) PG_GETARG_POINTER(0);
    spgLeafConsistentOut *out = (spgLeafConsistentOut *) PG_GETARG_POINTER(1);

    const Kmer *row;
    bool matches = true;

    /* We never ask for a recheck: all decisions are accurate */
    out->recheck = false;

    if (in->nkeys == 0)
    PG_RETURN_BOOL(false);

    /* Return original value if needed */
    if (in->returnData)
        out->leafValue = in->reconstructedValue;

    /* Check: you need a non null leafDatum */
    if (DatumGetPointer(in->leafDatum) == NULL)
        PG_RETURN_BOOL(false);

    row = (const Kmer *) DatumGetPointer(in->leafDatum);

    /* terminals along the length */
    if (row->len <= 0 || row->len > 32)
        PG_RETURN_BOOL(false);

    /* Loop on search clauses */
    for (int i = 0; i < in->nkeys && matches; i++)
    {
        ScanKey         sk     = in->scankeys + i;
        StrategyNumber  strat  = sk->sk_strategy;
        Datum           query  = sk->sk_argument;

        if (strat == 1) /* = (kmer = kmer) */
        {
            const Kmer *q = (const Kmer *) DatumGetPointer(query);
            if (q == NULL || q->len != row->len || q->value != row->value)
                matches = false;
        }
        else if (strat == 2) /* ^@ (starts_with) */
        {
            const Kmer *pref = (const Kmer *) DatumGetPointer(query);
            if (pref == NULL || pref->len <= 0 || pref->len > 32 || pref->len > row->len)
            {
                matches = false;
                break;
            }

            for (int j = 0; j < pref->len; j++)
            {
                if (kmer_base_at(row, j) != kmer_base_at(pref, j))
                {
                    matches = false;
                    break;
                }
            }
        }
        else if (strat == 3) /* @> (qkmer contient kmer) */
        {
            const Qkmer *pat = (const Qkmer *) DatumGetPointer(query);
            if (pat == NULL || pat->length <= 0 || pat->length > 32 || pat->length != row->len)
            {
                matches = false;
                break;
            }

            for (int j = 0; j < row->len; j++)
            {
                uint8 base = kmer_base_at(row, j);
                uint8 mask = iupac_mask_char(pat->data[j]);
                if ((mask & (1 << base)) == 0)
                {
                    matches = false;
                    break;
                }
            }
        }
        else
        {
            /* unknow strategie => no match */
            matches = false;
        }
    }

    PG_RETURN_BOOL(matches);
}
