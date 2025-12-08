# DNA Extension for PostgreSQL

A PostgreSQL extension written in C for efficient storage and analysis of DNA sequences, with support for k-mer operations and pattern matching.

## Overview

This extension introduces three custom data types for DNA sequence analysis:

- **dna**: variable-length DNA sequence (A, C, G, T)
- **kmer**: compact encoded subsequence (max length 32)
- **qkmer**: query k-mer supporting IUPAC ambiguous bases

## 🧩 Project Structure



## ⚙️ Build & Install

```bash
make
sudo make install
sudo -u postgres psql -c "CREATE EXTENSION dna;"
```

### Docker Setup

Build and run the Docker container:

```bash
# Build the container
docker build -t dna_ext:local .

# Run the container
docker run -d --name dna_ext_demo -p 5432:5432 dna_ext:local

# Connect to PostgreSQL
docker exec -it dna_ext_demo psql -U postgres -d dna_demo
```

Stop and remove the container:

```bash
docker stop dna_ext_demo
docker rm dna_ext_demo
```

##📦. Importing Real Data from NCBI SRA

### 📚 Purpose

This section explains how to import **real DNA sequences** from the **NCBI Sequence Read Archive (SRA)** into PostgreSQL.  
These datasets are used to test the `dna` type on realistic genomic data.

---

### 🧰 Step 1 — Install the SRA Toolkit

Install the official NCBI tools used to download and extract reads:

```bash
sudo apt install sra-toolkit -y
```

### Step 2: Download a Dataset

```bash
mkdir -p ~/dna_data
cd ~/dna_data
fastq-dump --split-spot --skip-technical --readids --read-filter pass --gzip SRR2584863
```

### 🧩 Step 3 — Extract Only the DNA Sequences

```bash
zcat SRR2584863.fastq.gz | awk 'NR%4==2' > sequences.txt
```

### 🧱 Step 4 — Create the Database and Table

```bash
head -n 100000 sequences.txt > small_sequences.txt
```

### Step 4: Create Database and Table

```sql
CREATE DATABASE dna_test;
\c dna_test;
CREATE EXTENSION dna;

CREATE TABLE dna_reads (
    id SERIAL PRIMARY KEY,
    seq dna
);
```

###📦 Step 5 — Import the Sequences

```bash
sudo chmod 644 ~/dna_data/sequences.txt
sudo chmod 755 ~/ ~/dna_data
```

Then import in PostgreSQL:

```sql
COPY dna_reads(seq)
FROM PROGRAM 'cat /path/to/sequences.txt'
WITH (FORMAT text);
```
###⚡ Step 6 — Use a Smaller Subset (if Disk Space is Limited)

```bash
head -n 100000 sequences.txt > small_sequences.txt
```

###🧹 Step 7 — Cleanup and Free Disk Space

When testing is complete:

```sql
DROP TABLE IF EXISTS dna_reads CASCADE;
VACUUM FULL;
```

```bash
rm -f ~/dna_data/*.fastq.gz
```

## Performance Testing

Run the included demo script:

```bash
docker exec -it dna_ext_demo psql -U postgres -d dna_demo -f /demo.sql
```

Use `EXPLAIN ANALYZE` to view query plans and verify index usage:

```sql
EXPLAIN ANALYZE
SELECT k.kmer, count(*)
FROM generate_kmers(sequence, 5) AS k(kmer)
GROUP BY k.kmer;
```

## Development

### Requirements
- PostgreSQL 12+
- GCC or compatible C compiler
- Make

### Testing
See `demo.sql` for comprehensive test cases covering:
- Type validation
- Function correctness
- Operator behavior
- Index performance
- K-mer counting

## License

This project was developed as part of the INFOH417 Database System Architecture course (2025-2026).

## Contributors

- Ethan Rogge
- Project supervised by ULB Database Systems faculty
