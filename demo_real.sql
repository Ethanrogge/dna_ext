
-- demo_real.sql
-- Demo de l’extension DNA sur données réelles (SRR2584863)
--
-- Hypothèses :
--   - Extension "dna" installée (CREATE EXTENSION dna;)
--   - Table réelle : dna_reads(id SERIAL?, seq dna)
--       (créée/importée par import_real_data.sh)

\echo '0. Setup : extension et info de base'

CREATE EXTENSION IF NOT EXISTS dna;

-- Brief info on the number of imported reads
SELECT count(*) AS nb_reads FROM dna_reads;


-- 1. Types dna, kmer, qkmer and length() function
\echo '1. Basic tests on dna, kmer, qkmer types and length() function'

SELECT 'ACGTACGT'::dna   AS dna_val,
       length('ACGTACGT'::dna)   AS dna_len;

SELECT 'ACGTA'::kmer     AS kmer_val,
       length('ACGTA'::kmer)     AS kmer_len;

SELECT 'ANGTA'::qkmer    AS qkmer_val,
       length('ANGTA'::qkmer)    AS qkmer_len;


-- 2. Kmer / Qkmer functions and operators

\echo '2. Functions equals / starts_with / contains and opérateurs =, ^@, @>'

-- equals() et opérateur =
SELECT kmer_equals('ACGTA'::kmer, 'ACGTA'::kmer) AS equals_true,
       kmer_equals('ACGTA'::kmer, 'ACGTT'::kmer) AS equals_false,
       'ACGTA'::kmer = 'ACGTA'::kmer       AS op_eq_true,
       'ACGTA'::kmer = 'ACGTT'::kmer       AS op_eq_false;

-- starts_with() et opérateur ^@
SELECT starts_with('ACG'::kmer, 'ACGTA'::kmer) AS starts_true,
       starts_with('ACG'::kmer, 'TCGTA'::kmer) AS starts_false,
       'ACGTA'::kmer ^@ 'ACG'::kmer            AS op_starts_true,
       'TCGTA'::kmer ^@ 'ACG'::kmer            AS op_starts_false;

-- contains() et opérateur @>
SELECT contains('ANGTA'::qkmer, 'ACGTA'::kmer) AS contains_true,
       contains('ANGTA'::qkmer, 'TCGTA'::kmer) AS contains_false,
       'ANGTA'::qkmer @> 'ACGTA'::kmer         AS op_contains_true,
       'ANGTA'::qkmer @> 'TCGTA'::kmer         AS op_contains_false;


-- 3. Subsample real reads

\echo '3. subsample real reads'

DROP TABLE IF EXISTS real_reads_sample;
CREATE TEMP TABLE real_reads_sample AS
SELECT id, seq
FROM dna_reads
ORDER BY id
LIMIT 1000;        

SELECT count(*) AS nb_sample_reads FROM real_reads_sample;

-- Display an example read
SELECT id, length(seq) AS read_len, seq
FROM real_reads_sample
ORDER BY id
LIMIT 3;


-- 4. generate_kmers() on real data

\echo '4. generate_kmers() on real data (k = 5) '

DROP TABLE IF EXISTS real_kmers;
CREATE TEMP TABLE real_kmers AS
SELECT r.id AS read_id,
       g.kmer
FROM real_reads_sample AS r,
     LATERAL generate_kmers(r.seq, 5) AS g(kmer);

-- Display some generated kmers
SELECT * FROM real_kmers
ORDER BY read_id, kmer
LIMIT 20;


-- 5. K-mer counting : total, distinct, unique

\echo '5. K-mer counting sur les données réelles (k = 5)'

-- Top 20 k-mers the most frequent
SELECT kmer, count(*) AS cnt
FROM real_kmers
GROUP BY kmer
ORDER BY cnt DESC, kmer
LIMIT 20;

-- Total, distinct et uniques
WITH counts AS (
    SELECT kmer, count(*) AS nb
    FROM real_kmers
    GROUP BY kmer
)
SELECT sum(nb) AS total_count,
       count(*) AS distinct_count,
       count(*) FILTER (WHERE nb = 1) AS unique_count
FROM counts;


-- 6. Functions / opérators on real kmers

\echo '6. Functions / opérators on real kmers'

-- choose one kmer to test
WITH one AS (
    SELECT kmer FROM real_kmers ORDER BY read_id LIMIT 1
)
SELECT 'Exemple de kmer réel' AS info, kmer, length(kmer) AS len
FROM one;

-- Equality test: search for this exact kmer in real_kmers
WITH one AS (
    SELECT kmer FROM real_kmers ORDER BY read_id LIMIT 1
)
SELECT rk.read_id, rk.kmer
FROM real_kmers rk, one
WHERE rk.kmer = one.kmer
LIMIT 10;

-- Prefix: all kmers starting with 'ACG'
SELECT read_id, kmer
FROM real_kmers
WHERE kmer ^@ 'ACG'::kmer
LIMIT 10;

-- Qkmer motif: ambiguous motif 'ANGTA'
SELECT read_id, kmer
FROM real_kmers
WHERE 'ANGTA'::qkmer @> kmer
LIMIT 10;


-- 7. Index SP-GiST on real kmers

\echo '7. Index SP-GiST on real kmers'

DROP TABLE IF EXISTS real_kmer_index_demo;
CREATE TABLE real_kmer_index_demo AS
SELECT kmer
FROM real_kmers;

ANALYZE real_kmer_index_demo;

DROP INDEX IF EXISTS real_kmer_spgist_idx;
CREATE INDEX real_kmer_spgist_idx
    ON real_kmer_index_demo
    USING spgist (kmer);

ANALYZE real_kmer_index_demo;

SELCT * FROM real_kmer_index_demo
-- Force PostgreSQL to use index rather than seq scan
SET enable_seqscan = off;

\echo '7.a Plan for the search for equality'
EXPLAIN (COSTS OFF)
SELECT * FROM real_kmer_index_demo
WHERE kmer = 'ACGTA'::kmer;

SELECT * FROM real_kmer_index_demo
WHERE kmer = 'ACGTA'::kmer
LIMIT 10;

\echo '7.b Plan for prefix search'

EXPLAIN (COSTS OFF)
SELECT * FROM real_kmer_index_demo
WHERE kmer ^@ 'ACG'::kmer;
SELECT * FROM real_kmer_index_demo
WHERE kmer ^@ 'ACG'::kmer
LIMIT 10;

\echo '7.c Plan for qkmer pattern search'
EXPLAIN (COSTS OFF)
SELECT * FROM real_kmer_index_demo
WHERE 'ANGTA'::qkmer @> kmer;

SELECT * FROM real_kmer_index_demo
WHERE 'ANGTA'::qkmer @> kmer
LIMIT 10;

RESET enable_seqscan;


-- 8. Fin

\echo '=== Demo terminée ==='
