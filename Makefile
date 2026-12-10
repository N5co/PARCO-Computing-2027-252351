# This file was initially written by Claude Sonnet 5.5 and then revisioned

# Triangle counting: build, test and run targets.
# Recipe lines start with a TAB.

CC      ?= gcc
STD     := -std=gnu11
WARN    := -Wall -Wextra
OPT     := -O3 -march=native -DNDEBUG
INC     := -I. -Iinclude

# make OMP=1 turns on OpenMP (for the parallel stage)
OMP     ?= 0
ifeq ($(OMP),1)
  OMPFLAG := -fopenmp
else
  OMPFLAG :=
endif

# build identity, embedded in the binary and written to the CSV
GIT     := $(shell git rev-parse --short HEAD 2>/dev/null || echo unknown)
DIRTY   := $(shell git diff --quiet HEAD 2>/dev/null && echo 0 || echo 1)

REL_FLAGS := $(STD) $(OPT) $(WARN) $(OMPFLAG) $(INC) \
             -DGIT_COMMIT='"$(GIT)"' -DGIT_DIRTY=$(DIRTY) \
             -DBUILD_FLAGS='"$(STD) $(OPT) $(OMPFLAG)"'

DBG_FLAGS := $(STD) -O0 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
             $(WARN) $(OMPFLAG) $(INC) \
             -DGIT_COMMIT='"$(GIT)"' -DGIT_DIRTY=$(DIRTY) \
             -DBUILD_FLAGS='"$(STD) -O0 -g sanitizers $(OMPFLAG)"'

HEADERS := $(wildcard *.h include/*.h)

# defaults for "make run" (override on the command line)
INPUT   ?=
WARMUP  ?= 2
RUNS    ?= 10
ORDER   ?= ASC
KERNEL  ?= MERGE
SEED    ?= 1

.PHONY: all debug test run sweep info clean FORCE

all: tc

# release binary: use this one for ALL timings
tc: main.c $(HEADERS) .build_stamp
	$(CC) $(REL_FLAGS) -o $@ main.c

# debug binary with sanitizers: use it to find memory bugs, never to time
debug: tc_debug

tc_debug: main.c $(HEADERS) .build_stamp
	$(CC) $(DBG_FLAGS) -o $@ main.c

# unit tests (tests/test_main.c includes the headers)
test: tests/test_main.c $(HEADERS)
	$(CC) $(DBG_FLAGS) -o tests/test_main tests/test_main.c
	./tests/test_main

# make run INPUT=data/ca-HepTh.txt ORDER=asc KERNEL=merge RUNS=10
run: tc
	@test -n "$(INPUT)" || { echo "usage: make run INPUT=file [ORDER=ORIG|ASC|DESC|RAND] [KERNEL=MERGE|BINARY] [WARMUP=n] [RUNS=n] [SEED=n]"; exit 1; }
	@mkdir -p results
	./tc --input $(INPUT) --warmup $(WARMUP) --runs $(RUNS) --kernel $(KERNEL) \
	     --order $(ORDER) --seed $(SEED)

# all four orderings on one input, one process each
sweep: tc
	@test -n "$(INPUT)" || { echo "usage: make sweep INPUT=file"; exit 1; }
	@mkdir -p results
	@for o in orig asc desc rand; do \
	  ./tc --input $(INPUT) --warmup $(WARMUP) --runs $(RUNS) --kernel $(KERNEL) \
	       --order $$o --seed $(SEED) || exit 1; \
	done

info:
	@echo "commit : $(GIT) (dirty=$(DIRTY))"
	@echo "release: $(CC) $(REL_FLAGS)"

# stamp file: changes when commit, dirty state or flags change, so the binary
# is rebuilt (and carries the right commit) without touching the sources
.build_stamp: FORCE
	@echo "$(GIT) $(DIRTY) $(STD) $(OPT) $(OMPFLAG)" | cmp -s - $@ || \
	  echo "$(GIT) $(DIRTY) $(STD) $(OPT) $(OMPFLAG)" > $@

FORCE:

clean:
	rm -f tc tc_debug tests/test_main .build_stamp