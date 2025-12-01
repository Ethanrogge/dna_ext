-- Ce fichier Genere un dataset fictif pour tester notre extension 
-- j'arrive pas importer un vrai dataset de SRA pour l'instant
-- (merci gpt pour l'instant)

-- Create the extension
CREATE EXTENSION IF NOT EXISTS dna;

-- Create a table for DNA sequences
CREATE TABLE dna_sequences (
    id SERIAL PRIMARY KEY,
    name VARCHAR(255),
    sequence dna,
    description TEXT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- Insert some sample DNA sequences
INSERT INTO dna_sequences (name, sequence, description) VALUES 
    ('Human Beta-globin fragment', 'ATGGTGCACCTGACTCCTGAGGAGAAGTCTGCCGTTACT', 'Part of human beta-globin gene'),
    ('E.coli promoter', 'TTGACAATTAATCATCGGCTCGTATAATGTGTGG', 'Bacterial promoter sequence'),
    ('Ribosome binding site', 'AGGAGGTT', 'Shine-Dalgarno sequence'),
    ('Start codon', 'ATG', 'Translation initiation codon'),
    ('Stop codon', 'TAA', 'Translation termination codon');

-- Show all sequences
SELECT 'All DNA sequences:' as demo;
SELECT id, name, sequence, description FROM dna_sequences ORDER BY id;

-- Demonstrate basic DNA operations
SELECT 'DNA Operations Demo:' as demo;

-- Length of sequences
SELECT name, sequence, length(sequence::text) as length 
FROM dna_sequences 
ORDER BY length DESC;

-- Find sequences containing ATG (start codon)
SELECT 'Sequences containing ATG:' as demo;
SELECT name, sequence 
FROM dna_sequences 
WHERE sequence::text LIKE '%ATG%';

-- Simple pattern matching
SELECT 'Pattern matching demo:' as demo;
SELECT name, sequence 
FROM dna_sequences 
WHERE sequence::text ~ '[AT]{3,}';  -- 3 or more A's or T's in a row

-- Test DNA utility functions
SELECT 'DNA Utility Functions:' as demo;

-- Test length function
SELECT 'Length of sequences:' as demo;
SELECT name, sequence, length(sequence) as length 
FROM dna_sequences 
ORDER BY length(sequence) DESC;

-- Test dna_complement
SELECT 'Complement of start codon ATG:' as demo;
SELECT dna_complement('ATG'::dna) as complement;

-- Test complement on all sequences
SELECT 'Complement of all sequences:' as demo;
SELECT name, sequence, dna_complement(sequence) as complement 
FROM dna_sequences 
ORDER BY id;

-- Test dna_reverse
SELECT 'Reverse of ATG:' as demo;
SELECT dna_reverse('ATG'::dna) as reversed;

-- Test dna_reverse_complement
SELECT 'Reverse complement of sequences:' as demo;
SELECT name, sequence, dna_reverse_complement(sequence) as reverse_complement 
FROM dna_sequences 
WHERE id <= 3;

-- Test dna_gc_content
SELECT 'GC content of sequences:' as demo;
SELECT name, sequence, ROUND(dna_gc_content(sequence)::numeric, 2) as gc_content_percent 
FROM dna_sequences 
ORDER BY dna_gc_content(sequence) DESC;

-- Test generate_kmers
SELECT 'Generate 3-mers from ATGCAT:' as demo;
SELECT k.kmer 
FROM generate_kmers('ATGCAT'::dna, 3) AS k(kmer);

-- Test generate_kmers on sequences
SELECT 'Generate 5-mers from beta-globin fragment:' as demo;
SELECT k.kmer 
FROM dna_sequences, generate_kmers(sequence, 5) AS k(kmer)
WHERE name = 'Human Beta-globin fragment'
LIMIT 10;

-- Test kmer operations
SELECT 'Kmer Operations:' as demo;

-- Test kmer equality
SELECT 'Test kmer equality:' as demo;
SELECT ('ATGCA'::kmer = 'ATGCA'::kmer) as equal, 
       ('ATGCA'::kmer = 'GCTAT'::kmer) as not_equal;

-- Test starts_with operator
SELECT 'Test starts_with (^@):' as demo;
SELECT 'ATGCAT'::kmer ^@ 'ATG'::kmer as starts_with_ATG,
       'ATGCAT'::kmer ^@ 'GCA'::kmer as starts_with_GCA;

-- Test kmer length
SELECT 'Test kmer length:' as demo;
SELECT 'ATGCA'::kmer as kmer, length('ATGCA'::kmer) as length;

-- Test qkmer with IUPAC codes
SELECT 'Qkmer Operations:' as demo;

-- Test contains operator with pattern
SELECT 'Test pattern matching with qkmer:' as demo;
SELECT 'ANGTA'::qkmer @> 'AAGTA'::kmer as matches_with_A,
       'ANGTA'::qkmer @> 'ACGTA'::kmer as matches_with_C,
       'ANGTA'::qkmer @> 'AGGTA'::kmer as matches_with_G,
       'ANGTA'::qkmer @> 'ATGTA'::kmer as matches_with_T,
       'ANGTA'::qkmer @> 'ATGCA'::kmer as no_match;

-- Test qkmer length
SELECT 'Test qkmer length:' as demo;
SELECT 'ANGTA'::qkmer as pattern, length('ANGTA'::qkmer) as length;

-- K-mer counting example
SELECT 'K-mer counting (5-mers from beta-globin):' as demo;
SELECT k.kmer, count(*) as frequency
FROM dna_sequences, generate_kmers(sequence, 5) AS k(kmer)
WHERE name = 'Human Beta-globin fragment'
GROUP BY k.kmer
ORDER BY count(*) DESC, k.kmer
LIMIT 10;

-- Test B-Tree operators (comparison)
SELECT 'Test kmer comparison operators:' as demo;
SELECT 'AAAAA'::kmer < 'CCCCC'::kmer as less_than,
       'TTTTT'::kmer > 'AAAAA'::kmer as greater_than,
       'ATGCA'::kmer <= 'ATGCA'::kmer as less_equal,
       'GCTAT'::kmer >= 'ATGCA'::kmer as greater_equal;

CREATE TABLE IF NOT EXISTS three_mers (
    id SERIAL PRIMARY KEY,
    sequence kmer
);

INSERT INTO three_mers (sequence) SELECT k.kmer FROM dna_sequences, generate_kmers(sequence, 3) AS k(kmer);

DROP INDEX IF EXISTS k_spgist;
CREATE INDEX k_spgist ON three_mers USING spgist (sequence);
ANALYZE three_mers;

SET enable_seqscan = off;

EXPLAIN (COSTS OFF) SELECT * FROM three_mers WHERE sequence = 'GTT';
SELECT 'Test spgist index equality:' as demo;
SELECT * FROM three_mers WHERE sequence = 'GTT';

SELECT 'Test spgist index prefix:' as demo;
SELECT * FROM three_mers WHERE sequence ^@ 'GT';

SELECT 'Test spgist index pattern match:' as demo;
SELECT * FROM three_mers WHERE 'GNC' @> sequence;

SELECT 'Extension successfully installed and working!' as status;
