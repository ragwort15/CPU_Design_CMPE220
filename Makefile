# Team 02 CPU simulator — CMPE 220
#
#   make            build ./cpu
#   make run        run both programs (8^2 and 8!)
#   make test       build and run the unit tests
#   make traces     save full step-by-step traces to output/
#   make clean      remove build files

CC      ?= gcc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2
SRC     = programs/assembler.c programs/cpu.c programs/dump.c programs/util.c programs/programs.c
HEADERS = programs/isa.h programs/assembler.h programs/cpu.h programs/dump.h programs/util.h programs/programs.h

all: cpu

cpu: $(SRC) programs/main.c $(HEADERS)
	$(CC) $(CFLAGS) -Iprograms -o $@ $(SRC) programs/main.c

test_cpu: $(SRC) tests/test_cpu.c $(HEADERS)
	$(CC) $(CFLAGS) -Iprograms -o $@ $(SRC) tests/test_cpu.c

test_fact_rec: $(SRC) tests/test_fact_rec.c $(HEADERS)
	$(CC) $(CFLAGS) -Iprograms -o $@ $(SRC) tests/test_fact_rec.c

run: cpu
	./cpu exp
	./cpu fact
	./cpu fact_rec

test: test_cpu test_fact_rec
	./test_cpu
	./test_fact_rec

traces: cpu
	mkdir -p output
	./cpu exp  > output/exp_trace.txt
	./cpu fact > output/fact_trace.txt
	./cpu fact_rec > output/fact_rec_trace.txt

clean:
	rm -f cpu test_cpu test_fact_rec cpu.exe test_cpu.exe test_fact_rec.exe

.PHONY: all run test traces clean
