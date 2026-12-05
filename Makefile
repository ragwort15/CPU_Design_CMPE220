# Team 02 CPU simulator — CMPE 220
#
#   make            build ./cpu
#   make run        run the programs (5+7, 6*7, 8^2, 8!)
#   make test       build and run the unit tests
#   make traces     save full step-by-step traces to output/
#   make clean      remove build files

CC      ?= gcc
# -fno-builtin: stop gcc from replacing our own loops with C library calls
#               (e.g. str_len -> strlen); only printf may be linked.
# -fno-stack-protector: no hidden __stack_chk_fail library call either.
CFLAGS  ?= -std=c99 -Wall -Wextra -O2 -fno-builtin -fno-stack-protector
SRC     = programs/assembler.c programs/cpu.c programs/dump.c programs/util.c programs/programs.c
HEADERS = programs/isa.h programs/assembler.h programs/cpu.h programs/dump.h programs/util.h programs/programs.h

all: cpu

cpu: $(SRC) programs/main.c $(HEADERS)
	$(CC) $(CFLAGS) -Iprograms -o $@ $(SRC) programs/main.c

test_cpu: $(SRC) tests/test_cpu.c $(HEADERS)
	$(CC) $(CFLAGS) -Iprograms -o $@ $(SRC) tests/test_cpu.c

run: cpu
	./cpu add
	./cpu mul
	./cpu exp
	./cpu fact

test: test_cpu
	./test_cpu

traces: cpu
	mkdir -p output
	./cpu add  > output/add_trace.txt
	./cpu mul  > output/mul_trace.txt
	./cpu exp  > output/exp_trace.txt
	./cpu fact > output/fact_trace.txt

clean:
	rm -f cpu test_cpu cpu.exe test_cpu.exe

.PHONY: all run test traces clean
