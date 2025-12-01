#!/usr/bin/env bash
set -euo pipefail

##############################################
# Configurable parameters
##############################################

# ID SRA à télécharger
SRA_ID="SRR2584863"

# Utilisateur Linux qui possède le home (à adapter si besoin)
LINUX_USER="${SUDO_USER:-$USER}"

# Répertoire où stocker les données FASTQ/texte
DATA_DIR="/home/${LINUX_USER}/dna_data"

# Paramètres PostgreSQL
PG_USER="postgres"      # user système + user postgres
DB_NAME="dna_test"
TABLE_NAME="dna_reads"

# Fichiers de sortie
SEQ_FILE="${DATA_DIR}/sequences.txt"
SMALL_SEQ_FILE="${DATA_DIR}/small_sequences.txt"

##############################################
# Helper: run as postgres
##############################################
run_psql() {
  sudo -u "${PG_USER}" psql -v ON_ERROR_STOP=1 "$@"
}

##############################################
# Step 1 — Install SRA Toolkit
##############################################
echo "==> Installing SRA Toolkit (if needed)..."
if ! command -v fastq-dump >/dev/null 2>&1; then
  sudo apt update
  sudo apt install -y sra-toolkit
else
  echo "SRA Toolkit already installed."
fi

##############################################
# Step 2 — Download SRA dataset
##############################################
echo "==> Creating data directory and downloading SRA dataset..."
mkdir -p "${DATA_DIR}"
cd "${DATA_DIR}"

if [ ! -f "${SRA_ID}_pass.fastq.gz" ]; then
  echo "Downloading ${SRA_ID} with fastq-dump..."
  fastq-dump \
    --split-spot \
    --skip-technical \
    --readids \
    --read-filter pass \
    --gzip \
    "${SRA_ID}"
else
  echo "File ${SRA_ID}_pass.fastq.gz already exists, skipping download."
fi

##############################################
# Step 3 — Extract only DNA sequences (A,C,G,T only)
##############################################
echo "==> Extracting DNA sequences (ACGT only) to ${SEQ_FILE}..."

# NR%4==2  : lignes séquence dans FASTQ
# toupper  : tout en majuscule
# /^[ACGT]+$/ : on ne garde que les lignes contenant uniquement A,C,G,T
zcat "${SRA_ID}_pass.fastq.gz" \
  | awk 'NR%4==2 { seq=toupper($0); if (seq ~ /^[ACGT]+$/) print seq }' \
  > "${SEQ_FILE}"

##############################################
# Step 4 — Create smaller subset (already filtered)
##############################################
echo "==> Creating smaller subset: ${SMALL_SEQ_FILE} (100k sequences, ACGT only)..."
head -n 100000 "${SEQ_FILE}" > "${SMALL_SEQ_FILE}"

##############################################
# Step 5 — Create database, extension, and table
##############################################
echo "==> Creating database ${DB_NAME} and table ${TABLE_NAME}..."

# Create database if it doesn't exist
if ! run_psql -tAc "SELECT 1 FROM pg_database WHERE datname='${DB_NAME}'" | grep -q 1; then
  run_psql -c "CREATE DATABASE ${DB_NAME};"
else
  echo "Database ${DB_NAME} already exists."
fi

# Create extension + table
run_psql -d "${DB_NAME}" <<EOF
CREATE EXTENSION IF NOT EXISTS dna;

CREATE TABLE IF NOT EXISTS ${TABLE_NAME} (
    id  SERIAL PRIMARY KEY,
    seq dna
);
EOF

##############################################
# Step 6 — Fix permissions and import sequences
##############################################
echo "==> Fixing file permissions for COPY FROM PROGRAM..."

sudo chmod 644 "${SEQ_FILE}"
sudo chmod 755 "/home/${LINUX_USER}" "${DATA_DIR}"

echo "==> Importing sequences into ${DB_NAME}.${TABLE_NAME}..."
run_psql -d "${DB_NAME}" <<EOF
COPY ${TABLE_NAME}(seq)
FROM PROGRAM 'cat ${SEQ_FILE}'
WITH (FORMAT text);
EOF