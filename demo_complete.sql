-- ============================================================================
-- COMPLETE DEMONSTRATION WITH REAL DATA SRR2584863
-- ============================================================================

\echo '=== DNA EXTENSION DEMONSTRATION WITH REAL DATA ==='
\echo ''

-- ============================================================================
-- 1. DATASET STATISTICS
-- ============================================================================
\echo '1. DATASET STATISTICS'
\echo '----------------------------------------'

SELECT 
    count(*) as total_reads,
    min(length(seq)) as min_length,
    max(length(seq)) as max_length,
    avg(length(seq))::int as avg_length,
    pg_size_pretty(pg_total_relation_size('dna_reads')) as table_size
FROM dna_reads;

\echo ''

-- ============================================================================
-- 2. SEQUENCE EXAMPLES
-- ============================================================================
\echo '2. SEQUENCE EXAMPLES'
\echo '----------------------------------------'

SELECT 
    id, 
    length(seq) as len, 
    left(seq::text, 60) || '...' as sequence
FROM dna_reads 
ORDER BY id 
LIMIT 5;

\echo ''

-- ============================================================================
-- 3. GC CONTENT ANALYSIS
-- ============================================================================
\echo '3. GC CONTENT ANALYSIS'
\echo '----------------------------------------'

SELECT 
    round(min(dna_gc_content(seq))::numeric, 2) as min_gc,
    round(max(dna_gc_content(seq))::numeric, 2) as max_gc,
    round(avg(dna_gc_content(seq))::numeric, 2) as avg_gc
FROM dna_reads;

\echo ''
\echo 'GC content distribution (10% bins):'

SELECT 
    (dna_gc_content(seq)::int / 10) * 10 as gc_range,
    count(*) as nb_sequences
FROM dna_reads
GROUP BY gc_range
ORDER BY gc_range;

\echo ''

-- ============================================================================
-- 4. DNA FUNCTIONS - EXAMPLES
-- ============================================================================
\echo '4. DNA FUNCTIONS (examples on one sequence)'
\echo '----------------------------------------'

WITH sample AS (
    SELECT seq FROM dna_reads WHERE id = 1
)
SELECT 
    'Original' as type,
    left(seq::text, 40) || '...' as sequence
FROM sample
UNION ALL
SELECT 
    'Complement' as type,
    left(dna_complement(seq)::text, 40) || '...' as sequence
FROM sample
UNION ALL
SELECT 
    'Reverse' as type,
    left(dna_reverse(seq)::text, 40) || '...' as sequence
FROM sample
UNION ALL
SELECT 
    'Rev-Comp' as type,
    left(dna_reverse_complement(seq)::text, 40) || '...' as sequence
FROM sample;

\echo ''

-- ============================================================================
-- 5. K-MER GENERATION
-- ============================================================================
\echo '5. 5-MER GENERATION (on 1000 reads)'
\echo '----------------------------------------'

DROP TABLE IF EXISTS real_kmers;
CREATE TABLE real_kmers AS
SELECT 
    r.id AS read_id,
    g.kmer
FROM dna_reads AS r,
     LATERAL generate_kmers(r.seq, 5) AS g(kmer)
WHERE r.id <= 1000;

SELECT 
    count(*) as total_kmers,
    count(DISTINCT kmer) as distinct_kmers,
    pg_size_pretty(pg_total_relation_size('real_kmers')) as table_size
FROM real_kmers;

\echo ''

-- ============================================================================
-- 6. K-MER COUNTING
-- ============================================================================
\echo '6. TOP 20 MOST FREQUENT K-MERS'
\echo '----------------------------------------'

SELECT 
    kmer, 
    count(*) as frequency
FROM real_kmers
GROUP BY kmer
ORDER BY frequency DESC, kmer
LIMIT 20;

\echo ''

-- ============================================================================
-- 7. K-MER STATISTICS
-- ============================================================================
\echo '7. K-MER STATISTICS'
\echo '----------------------------------------'

WITH counts AS (
    SELECT kmer, count(*) AS nb
    FROM real_kmers
    GROUP BY kmer
)
SELECT 
    sum(nb) AS total_count,
    count(*) AS distinct_count,
    count(*) FILTER (WHERE nb = 1) AS unique_count,
    round(avg(nb)::numeric, 2) AS avg_frequency,
    max(nb) AS max_frequency
FROM counts;

\echo ''

-- ============================================================================
-- 8. SEARCH OPERATORS
-- ============================================================================
\echo '8. SEARCH OPERATORS'
\echo '----------------------------------------'

\echo 'a) Equality (=): search for ACGTA'
SELECT count(*) as nb_matches
FROM real_kmers
WHERE kmer = 'ACGTA'::kmer;

\echo ''
\echo 'b) Prefix (^@): k-mers starting with ACG'
SELECT count(*) as nb_matches
FROM real_kmers
WHERE kmer ^@ 'ACG'::kmer;

\echo ''
\echo 'c) Ambiguous pattern (@>): ANGTA (N = A/C/G/T)'
SELECT count(*) as nb_matches
FROM real_kmers
WHERE 'ANGTA'::qkmer @> kmer;

\echo ''

-- ============================================================================
-- 9. SP-GIST INDEX
-- ============================================================================
\echo '9. SP-GIST INDEX CREATION'
\echo '----------------------------------------'

CREATE INDEX IF NOT EXISTS real_kmer_spgist_idx 
ON real_kmers 
USING spgist(kmer);

ANALYZE real_kmers;

SELECT 
    pg_size_pretty(pg_relation_size('real_kmer_spgist_idx')) as index_size,
    pg_size_pretty(pg_relation_size('real_kmers')) as table_size;

\echo ''

-- ============================================================================
-- 10. PERFORMANCE WITH INDEX
-- ============================================================================
\echo '10. EXECUTION PLAN WITH INDEX'
\echo '----------------------------------------'

-- Force index usage
SET enable_seqscan = off;

\echo 'Plan for equality search:'
EXPLAIN (COSTS OFF)
SELECT * FROM real_kmers 
WHERE kmer = 'ACGTA'::kmer
LIMIT 5;

\echo ''
\echo 'Plan for prefix search:'
EXPLAIN (COSTS OFF)
SELECT * FROM real_kmers 
WHERE kmer ^@ 'ACG'::kmer
LIMIT 5;

RESET enable_seqscan;

\echo ''

-- ============================================================================
-- 11. SEARCH RESULT EXAMPLES
-- ============================================================================
\echo '11. SEARCH RESULT EXAMPLES'
\echo '----------------------------------------'

\echo 'Search k-mers = ACGTA:'
SELECT read_id, kmer 
FROM real_kmers 
WHERE kmer = 'ACGTA'::kmer 
LIMIT 5;

\echo ''
\echo 'Search k-mers starting with ACG:'
SELECT read_id, kmer 
FROM real_kmers 
WHERE kmer ^@ 'ACG'::kmer 
LIMIT 5;

\echo ''
\echo 'Search ambiguous pattern ANGTA:'
SELECT read_id, kmer 
FROM real_kmers 
WHERE 'ANGTA'::qkmer @> kmer 
LIMIT 5;

\echo ''

-- ============================================================================
-- 12. ADVANCED ANALYSIS
-- ============================================================================
\echo '12. ADVANCED ANALYSIS'
\echo '----------------------------------------'

\echo 'Distribution of first characters in k-mers:'
SELECT 
    left(kmer::text, 1) as first_base,
    count(*) as frequency,
    round(100.0 * count(*) / sum(count(*)) OVER (), 2) as percentage
FROM real_kmers
GROUP BY first_base
ORDER BY frequency DESC;

\echo ''

\echo '=== END OF DEMONSTRATION ==='
