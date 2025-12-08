#ifndef DNA_COMMON_H
#define DNA_COMMON_H

#include "postgres.h"
#include "fmgr.h"
#include <ctype.h>
#include <string.h>

bool is_valid_dna_char(char c);
void normalize_dna(char *s);
bool is_valid_iupac(char c);
extern bool is_valid_iupac(char c);
#endif
