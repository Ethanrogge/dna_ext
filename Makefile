EXTENSION = dna
MODULE_big = dna_ext
OBJS = src/dna.o src/kmer.o src/qkmer.o src/common.o src/kmer_btree.o src/kmer_spgist.o

DATA = sql/dna--1.0.sql

PG_CONFIG = pg_config
PGXS := $(shell $(PG_CONFIG) --pgxs)
include $(PGXS)

run :
	docker exec dna_ext_demo psql -U postgres -d dna_demo -f /demo_complete.sql