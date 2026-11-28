# CPU Design — CMPE 220 (Team 02)

**Team 02:** Saima Ashraf · Geeshitha Mamidi · Anupama Singh

A simulator for a 16-bit CPU of our own design. It assembles a program written in our assembly language, runs it, and prints the RAM block holding the program and its data after every instruction.

- Project description: [`Description.md`](Description.md)
- Instruction set: [`docs/isa/FINALIZED_ISA.md`](docs/isa/FINALIZED_ISA.md)
- Diagrams: [`docs/diagrams/`](docs/diagrams/)

## How to run

Requires a C compiler (`gcc` or `clang`) and `make`. No other libraries.

```bash
unzip cpu_design_team02.zip
cd cpu_design_team02

make                          # builds ./cpu
./cpu exp                     # 8²  -> RAM[0x40] = 64
./cpu fact                    # 8!  -> RAM[0x40] = 40320
./cpu fact_rec                # recursive fact(5) -> RAM[0x41] = 120
```

Without `make`, build with one command:

```bash
gcc -std=c99 -O2 -Iprograms -o cpu programs/assembler.c programs/cpu.c programs/dump.c programs/util.c programs/programs.c programs/main.c
```

The programs are chosen **by name** (`exp`, `fact`, `fact_rec`). Their assembly text is built into the simulator (`programs/programs.c`; the same text is in `programs/exp.asm`, `fact.asm` and `fact_rec.asm` for easy reading). The course rules allow no library function except for printing, so the simulator never opens a file; everything it prints uses `printf`.

Each run prints the RAM block once after loading, again after **every** instruction, and a final state at `HALT`.

| Command | What it does |
| --- | --- |
| `./cpu fact --quiet` | Print only the loaded and final memory |
| `./cpu fact > fact_trace.txt` | Save the full step-by-step trace to a file |
| `make run` | Build and run both programs |
| `make test` | Build and run the unit tests (checks every value in `docs/EXPECTED_RESULTS.md`) |
| `make traces` | Regenerate the saved traces in `output/` |

Saved traces of both programs are in [`output/`](output/).

## Reading the output

```
     Addr  Seg    Hex     Binary               Contents
 PC> 0x04  text   0x81FF  1000 0001 1111 1111  ADDI R1, -1
     0x40  data   0x9D80  1001 1101 1000 0000  40320  (signed -25216)  *
 R0 =0008  R1 =0008  R2 =0007* R3 =0000 ...
 PC=0x05  IR=0x82FF  SP=0xFF  FLAGS: Z=0  N=0  C=1* V=0
```

| Mark | Meaning |
| --- | --- |
| `PC>` | Next instruction to be fetched |
| `SP>` | Top of the stack (most recently pushed item) |
| `*` | Cell, register, SP or flag changed by the instruction just executed |
| Contents | Text segment: decoded instruction · Data segment: value |

Each trace starts with a short legend explaining these marks.

Below each memory block: registers R0–R15 (hex), PC, IR, SP and the flags Z, N, C, V.

## Repository layout

| Path | Purpose | Owner |
| --- | --- | --- |
| `programs/isa.h` | Finalized ISA constants | Saima |
| `programs/assembler.c`, `.h` | Two-pass assembler: assembly text → 16-bit words in RAM | Saima |
| `programs/util.c`, `.h` | Our own string, number and text-builder helpers (replace the C library) | Saima |
| `programs/programs.c`, `.h` | The assembly programs, stored as strings and looked up by name | Saima |
| `programs/cpu.c`, `.h` | CPU core: registers, flags, full-descending stack, fetch → decode → execute | Anupama |
| `programs/main.c` | Command-line entry point (`./cpu <name>`) | Anupama |
| `programs/dump.c`, `.h` | Memory and register printouts after every instruction | Anupama (baseline) / Geeshitha |
| `programs/exp.asm` | 8² written directly in our assembly (same text as in `programs.c`) | Saima |
| `programs/fact.c`, `fact.asm` | 8! in C and its hand translation | Saima |
| `programs/fact_rec.c`, `fact_rec.asm` | Recursive fact(5) = 120 in C and its hand translation | Saima |
| `tests/test_cpu.c` | Unit tests for the CPU | Anupama |
| `tests/test_fact_rec.c` | Checks the recursive program: encoding, stack at every call, result | Saima |
| `docs/` | ISA, diagrams, C ↔ assembly translations, expected results and expected layout | Saima |
| `output/` | Saved step-by-step traces | — |
| `Makefile` | Build, run, test and trace targets | Anupama |
