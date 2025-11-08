--- DNA TYPE

CREATE FUNCTION dna_in(cstring)
RETURNS dna AS 'MODULE_PATHNAME', 'dna_in'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION dna_out(dna)
RETURNS cstring AS 'MODULE_PATHNAME', 'dna_out'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION length(dna)
RETURNS int AS 'MODULE_PATHNAME', 'dna_length'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION dna_complement(dna)
RETURNS dna AS 'MODULE_PATHNAME', 'dna_complement'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION dna_reverse(dna)
RETURNS dna AS 'MODULE_PATHNAME', 'dna_reverse'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION dna_reverse_complement(dna)
RETURNS dna AS 'MODULE_PATHNAME', 'dna_reverse_complement'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION dna_gc_content(dna)
RETURNS float8 AS 'MODULE_PATHNAME', 'dna_gc_content'
LANGUAGE C IMMUTABLE STRICT;

CREATE TYPE dna (
    INPUT = dna_in,
    OUTPUT = dna_out,
    INTERNALLENGTH = VARIABLE
);

-- KMER TYPE

CREATE FUNCTION kmer_in(cstring)
RETURNS kmer AS 'MODULE_PATHNAME', 'kmer_in'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION kmer_out(kmer)
RETURNS cstring AS 'MODULE_PATHNAME', 'kmer_out'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION length(kmer)
RETURNS int AS 'MODULE_PATHNAME', 'kmer_length'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION generate_kmers(dna, int)
RETURNS SETOF kmer AS 'MODULE_PATHNAME', 'generate_kmers'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION starts_with(kmer, kmer)
RETURNS boolean AS 'MODULE_PATHNAME', 'starts_with'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION kmer_hash(kmer)
RETURNS int AS 'MODULE_PATHNAME', 'kmer_hash'
LANGUAGE C IMMUTABLE STRICT;

CREATE TYPE kmer (
    INPUT = kmer_in,
    OUTPUT = kmer_out,
    INTERNALLENGTH = 16,
    ALIGNMENT = double,
    STORAGE = PLAIN
);


CREATE OPERATOR ^@ (
    LEFTARG = kmer,
    RIGHTARG = kmer,
    PROCEDURE = starts_with
);

/* Kmer B-Tree comparisons functinos */

CREATE OR REPLACE FUNCTION kmer_equals(kmer, kmer)
RETURNS boolean AS 'MODULE_PATHNAME', 'kmer_equals'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE OR REPLACE FUNCTION kmer_lt(kmer, kmer)
RETURNS boolean AS 'MODULE_PATHNAME', 'kmer_lt'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE OR REPLACE FUNCTION kmer_gt(kmer, kmer)
RETURNS boolean AS 'MODULE_PATHNAME', 'kmer_gt'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE OR REPLACE FUNCTION kmer_ge(kmer, kmer)
RETURNS boolean AS 'MODULE_PATHNAME', 'kmer_ge'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

CREATE OR REPLACE FUNCTION kmer_le(kmer, kmer)
RETURNS boolean AS 'MODULE_PATHNAME', 'kmer_le'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;
  
/* Kmer B-Tree comparisons operators */

CREATE OPERATOR = (
    LEFTARG = kmer,
    RIGHTARG = kmer,
    PROCEDURE = kmer_equals,
    COMMUTATOR = '=',
    NEGATOR = '<>',
    RESTRICT = eqsel,
    JOIN = eqjoinsel
);

CREATE OPERATOR < (
    LEFTARG = kmer,
    RIGHTARG = kmer,
    PROCEDURE = kmer_lt,
    COMMUTATOR = >,
    NEGATOR = >=
);

CREATE OPERATOR > (
    LEFTARG = kmer,
    RIGHTARG = kmer,
    PROCEDURE = kmer_gt,
    COMMUTATOR = <,
    NEGATOR = <=
);

CREATE OPERATOR >= (
    LEFTARG = kmer,
    RIGHTARG = kmer,
    PROCEDURE = kmer_ge,
    COMMUTATOR = <=,
    NEGATOR = <
);

CREATE OPERATOR <= (
    LEFTARG = kmer,
    RIGHTARG = kmer,
    PROCEDURE = kmer_le,
    COMMUTATOR = >=,
    NEGATOR = >
);

/* Kmer B-Tree support function */

CREATE OR REPLACE FUNCTION kmer_val_cmp(kmer, kmer)
RETURNS integer AS 'MODULE_PATHNAME', 'kmer_val_cmp'
LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

/* Kmer B-Tree operator class */

CREATE OPERATOR CLASS kmer_val_ops
DEFAULT FOR TYPE kmer USING btree
AS
        OPERATOR        1       <  ,
        OPERATOR        2       <= ,
        OPERATOR        3       =  ,
        OPERATOR        4       >= ,
        OPERATOR        5       >  ,
        FUNCTION        1       kmer_val_cmp(kmer, kmer);


-- QKMER TYPE

CREATE FUNCTION qkmer_in(cstring)
RETURNS qkmer AS 'MODULE_PATHNAME', 'qkmer_in'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION qkmer_out(qkmer)
RETURNS cstring AS 'MODULE_PATHNAME', 'qkmer_out'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION length(qkmer)
RETURNS int AS 'MODULE_PATHNAME', 'qkmer_length'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION contains(qkmer, kmer)
RETURNS boolean as 'MODULE_PATHNAME', 'contains'
LANGUAGE C IMMUTABLE STRICT;

CREATE TYPE qkmer (
    INPUT = qkmer_in,
    OUTPUT = qkmer_out,
    INTERNALLENGTH = 34,
    ALIGNMENT = char,
    STORAGE = PLAIN
);

CREATE OPERATOR @> (
    LEFTARG = qkmer,
    RIGHTARG = kmer,
    PROCEDURE = contains
);

-- callbacks
CREATE FUNCTION spgist_kmer_config(internal, internal)
RETURNS void AS 'MODULE_PATHNAME', 'spgist_kmer_config'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION spgist_kmer_choose(internal, internal)
RETURNS void AS 'MODULE_PATHNAME', 'spgist_kmer_choose'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION spgist_kmer_picksplit(internal, internal)
RETURNS void AS 'MODULE_PATHNAME', 'spgist_kmer_picksplit'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION spgist_kmer_inner_consistent(internal, internal)
RETURNS void AS 'MODULE_PATHNAME', 'spgist_kmer_inner_consistent'
LANGUAGE C IMMUTABLE STRICT;

CREATE FUNCTION spgist_kmer_leaf_consistent(internal, internal )
RETURNS bool AS 'MODULE_PATHNAME', 'spgist_kmer_leaf_consistent'
LANGUAGE C IMMUTABLE STRICT;

-- SP-GiST opclass
CREATE OPERATOR CLASS spgist_kmer_ops
DEFAULT FOR TYPE kmer USING spgist AS
    STORAGE kmer,
    OPERATOR 1 = (kmer, kmer),
    OPERATOR 2 ^@ (kmer, kmer),
    OPERATOR 3 @> (qkmer, kmer),
    FUNCTION 1 spgist_kmer_config(internal, internal),
    FUNCTION 2 spgist_kmer_choose(internal, internal),
    FUNCTION 3 spgist_kmer_picksplit(internal, internal),
    FUNCTION 4 spgist_kmer_inner_consistent(internal, internal),
    FUNCTION 5 spgist_kmer_leaf_consistent(internal, internal);


