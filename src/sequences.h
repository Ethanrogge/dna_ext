#ifndef SEQUENCES_H
#define SEQUENCES_H

#include "postgres.h"

/*
 * Type DNA : varlena
 */
typedef struct
{
    int32   vl_len_;    /* varlena header */
    int32   length;     /* longueur logique */
    char    data[FLEXIBLE_ARRAY_MEMBER];
} DNA;

/*
 * Type kmer : 16 octets, alignement double
 *   - len : longueur logique (1..32)
 *   - value : encodage 2 bits/base
 */
typedef struct
{
    uint8   len;
    uint64  value;
} Kmer;

/*
 * Type qkmer : 34 octets, alignement char
 *   length = longueur logique (1..32)
 *   data   = motif IUPAC (A,C,G,T,R,Y,N) + '\0' possible
 */
typedef struct
{
    uint8   length;     /* 1 octet */
    char    data[33];   /* 33 = 32 bases max + '\0' éventuel */
} Qkmer;

#endif /* SEQUENCES_H */

