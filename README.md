# DNA Extension for PostgreSQL 🧬

This project is a PostgreSQL extension written in C that introduces three custom data types for DNA sequence analysis:

- **dna**: variable-length DNA sequence (A, C, G, T)
- **kmer**: compact encoded subsequence (max length 32)
- **qkmer**: query k-mer supporting IUPAC ambiguous bases

## 🧩 Project Structure



## ⚙️ Build & Install

```bash
make
sudo make install
sudo -u postgres psql -c "CREATE EXTENSION dna;"


## Proposition de conteneurisation

#on build le conteneur
docker build -t dna_ext:local .
#on lance le conteneur 
docker run -d --name dna_ext_demo -p 5432:5432 dna_ext:local
#on lance le terminal dans le conteneur
docker exec -it dna_ext_demo bash
#on lance le terminal postgreSQL
psql -U postgres -d dna_demo

#pour arreter et supprimer le conteneur 
\q
exit
docker stop dna_demo_db
docker rm dna_demo_db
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

### Step 2 - Download a public dataset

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
sudo -u postgres psql

CREATE DATABASE dna_test;
\c dna_test;
CREATE EXTENSION dna;

CREATE TABLE dna_reads (
    id  SERIAL PRIMARY KEY,
    seq dna
);
```

###📦 Step 5 — Import the Sequences

```bash
sudo chmod 644 /home/username/dna_data/sequences.txt
sudo chmod 755 /home/username /home/username/dna_data

#in psql database: dna_test
```bash
COPY dna_reads(seq)
FROM PROGRAM 'cat /home/ethan/dna_data/sequences.txt'
WITH (FORMAT text);
```
###⚡ Step 6 — Use a Smaller Subset (if Disk Space is Limited)

```bash
head -n 100000 sequences.txt > small_sequences.txt
```

###🧹 Step 7 — Cleanup and Free Disk Space

When testing is complete:

```bash
DROP TABLE IF EXISTS dna_reads CASCADE;
VACUUM FULL;

rm -f ~/dna_data/*.fastq.gz
```
