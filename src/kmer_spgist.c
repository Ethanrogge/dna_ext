#include "postgres.h"
#include "fmgr.h"
#include "access/spgist.h"
#include "utils/builtins.h"
#include "utils/varlena.h"
#include "access/stratnum.h"
#include "catalog/pg_type.h"
#include <ctype.h>

#include "common.h"
#include "sequences.h"

PG_FUNCTION_INFO_V1(spgist_kmer_config);
PG_FUNCTION_INFO_V1(spgist_kmer_choose);
PG_FUNCTION_INFO_V1(spgist_kmer_picksplit);
PG_FUNCTION_INFO_V1(spgist_kmer_inner_consistent);
PG_FUNCTION_INFO_V1(spgist_kmer_leaf_consistent);

/*
 * Mapping des bases vers les enfants de l’arbre SP-GiST
 * 0 = A, 1 = C, 2 = G, 3 = T
 */
static inline int
base_to_child(uint8 b)
{
    return (int) b;
}

/*
 * Récupère la base à la position pos dans un Kmer encodé
 * pos va de 0 à len-1.
 */
static inline uint8
kmer_base_at(const Kmer *k, int pos)
{
    uint64 v = k->value;
    int    shift = 2 * (k->len - pos - 1);

    return (v >> shift) & 0x3;
}

/*
 * Masque pour un caractère IUPAC (A,C,G,T,R,Y,N)
 * utilisé pour les requêtes qkmer @> kmer.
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
        case 'R': return (1 << 0) | (1 << 2);              /* A ou G  */
        case 'Y': return (1 << 1) | (1 << 3);              /* C ou T  */
        case 'N': return (1 << 0) | (1 << 1) | (1 << 2) | (1 << 3); /* n’importe quelle base */
        default:
            ereport(ERROR,
                    (errmsg("invalid IUPAC character in kmer: %c", p)));
    }
}

/*
 * Configuration : on stocke directement le type kmer dans les feuilles,
 * pas de préfixe ni de label.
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
 * Choix du nœud enfant pour un kmer donné.
 * On ne découpe que sur la base à la position "depth" (in->level).
 */
Datum
spgist_kmer_choose(PG_FUNCTION_ARGS)
{
    spgChooseIn  *in  = (spgChooseIn  *) PG_GETARG_POINTER(0);
    spgChooseOut *out = (spgChooseOut *) PG_GETARG_POINTER(1);

    int depth = in->level;
    const Kmer *kmer = (const Kmer *) DatumGetPointer(in->datum);

    if (in->allTheSame || depth >= kmer->len)
    {
        out->resultType = spgMatchNode;
        out->result.matchNode.nodeN     = 0;
        out->result.matchNode.levelAdd  = 0;
        out->result.matchNode.restDatum = in->datum;
        PG_RETURN_VOID();
    }

    out->resultType = spgMatchNode;
    out->result.matchNode.nodeN     = kmer_base_at(kmer, depth);
    out->result.matchNode.levelAdd  = 0;
    out->result.matchNode.restDatum = in->datum;

    PG_RETURN_VOID();
}


/*
 * picksplit : lors d’un split de page, on répartit les k-mers
 * entre les 4 enfants selon la base à la position "depth".
 */
Datum
spgist_kmer_picksplit(PG_FUNCTION_ARGS)
{
    spgPickSplitIn  *in  = (spgPickSplitIn *) PG_GETARG_POINTER(0);
    spgPickSplitOut *out = (spgPickSplitOut *) PG_GETARG_POINTER(1);

    const int nNodes = 4;       /* A,C,G,T */
    int       depth  = in->level;

    out->nNodes          = nNodes;
    out->nodeLabels      = NULL;    /* pas de labels */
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
 * inner_consistent : à partir des clauses de la requête on détermine
 * quels enfants il faut explorer.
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
    uint8 mask  = 0x0F;      /* 4 bits : A,C,G,T */

    out->nNodes      = 0;
    out->nodeNumbers = (int *) palloc(sizeof(int) * 4);
    out->levelAdds   = NULL;  /* on ne change pas la profondeur */

    /* Pas de condition : on explore tous les nœuds */
    if (in->nkeys == 0)
    {
        out->nNodes      = 4;
        out->nodeNumbers[0] = 0;
        out->nodeNumbers[1] = 1;
        out->nodeNumbers[2] = 2;
        out->nodeNumbers[3] = 3;
        PG_RETURN_VOID();
    }

    for (int i = 0; i < in->nkeys; i++)
    {
        StrategyNumber strat      = in->scankeys[i].sk_strategy;
        Datum          queryDatum = in->scankeys[i].sk_argument;

        if (strat == 1)               /* = */
        {
            const Kmer *queryKmer = (const Kmer *) DatumGetPointer(queryDatum);

            if (depth >= queryKmer->len)
            {
                mask = 0;
                break;
            }
            mask &= (1 << kmer_base_at(queryKmer, depth));
        }
        else if (strat == 2)          /* ^@ (préfixe) */
        {
            const Kmer *pref = (const Kmer *) DatumGetPointer(queryDatum);

            if (depth < pref->len)
                mask &= (1 << kmer_base_at(pref, depth));
        }
        else if (strat == 3)          /* qkmer @> kmer */
        {
            const Qkmer *pat = (const Qkmer *) DatumGetPointer(queryDatum);

            if (depth < pat->length)
                mask &= iupac_mask_char(pat->data[depth]);
        }
        else
        {
            /* opérateur non supporté par l’index */
            mask = 0;
            break;
        }
    }

    for (int child = 0; child < 4; child++)
    {
        if (mask & (1 << child))
            out->nodeNumbers[out->nNodes++] = child;
    }

    PG_RETURN_VOID();
}

/*
 * leaf_consistent : vérifie si la valeur stockée dans la feuille
 * satisfait les conditions de la requête.
 */
Datum
spgist_kmer_leaf_consistent(PG_FUNCTION_ARGS)
{
    spgLeafConsistentIn  *in  = (spgLeafConsistentIn  *) PG_GETARG_POINTER(0);
    spgLeafConsistentOut *out = (spgLeafConsistentOut *) PG_GETARG_POINTER(1);

    elog(WARNING, "leaf_consistent: nkeys=%d", in->nkeys);

    const Kmer *row;
    bool matches = true;

    /* On ne demande jamais de recheck : toutes les décisions sont exactes */
    out->recheck = false;

    if (in->nkeys == 0)
    PG_RETURN_BOOL(false);

    /* Renvoyer la valeur originale si besoin */
    if (in->returnData)
        out->leafValue = in->reconstructedValue;

    /* Vérif : il faut un leafDatum non nul */
    if (DatumGetPointer(in->leafDatum) == NULL)
        PG_RETURN_BOOL(false);

    row = (const Kmer *) DatumGetPointer(in->leafDatum);

    /* bornes sur la longueur */
    if (row->len <= 0 || row->len > 32)
        PG_RETURN_BOOL(false);

    /* Boucle sur les clauses de recherche */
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
            /* stratégie inconnue => pas de match */
            matches = false;
        }
    }

    PG_RETURN_BOOL(matches);
}
