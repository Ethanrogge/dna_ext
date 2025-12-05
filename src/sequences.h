#ifndef SEQUENCES_H
#define SEQUENCES_H

#include "postgres.h"

/*
 * Type DNA : varlena
 */
typedef struct
{
    int32   vl_len_;    /* varlena header */
    int32   length;     /* logical length */
    char    data[FLEXIBLE_ARRAY_MEMBER];
} DNA;

/*
 * Type kmer : 16 bytes, double alignment
 *   - len : logical length (1..32)
 *   - value : 2 bits per base encoding
 */
typedef struct
{
    uint8   len;
    uint64  value;
} Kmer;

/*
 * Type qkmer : 34 bytes, char alignment
 *   length = logical length (1..32)
 *   data   =  IUPAC (A,C,G,T,R,Y,N) + '\0' eventuel
 */
typedef struct
{
    uint8   length;     /* 1 byte*/
    char    data[33];   /* 33 = 32 bases max + '\0' eventuel */
} Qkmer;

#endif /* SEQUENCES_H */

