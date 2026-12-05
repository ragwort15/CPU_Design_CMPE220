# Team 02 CPU Design — CMPE 220

**Team 02:** Saima Ashraf · Geeshitha Mamidi · Anupama Singh

A 16-bit CPU of our own design, simulated in C. The simulator loads a program into a 256-word RAM, runs it one instruction at a time, and after **every** instruction prints the memory block (hex, binary, ASCII, decoded), the registers and the ALU.

| Program | Written in | Computes | Steps |
| --- | --- | --- | --- |
| `add` | C (`programs/add.c`), hand-translated to `programs/add.asm` | 5 + 7 = 12 | 5 |
| `mul` | C (`programs/mul.c`), hand-translated to `programs/mul.asm` | 6 × 7 = 42 | 5 |
| `exp` | Our assembly, directly (`programs/exp.asm`) | 8² = 64 | 29 |
| `fact` | C (`programs/fact.c`), hand-translated to `programs/fact.asm` | 8! = 40320 | 33 |

## How to compile and run

Requires a C compiler (`gcc` or `clang`) and `make`. No other libraries.

```bash
unzip cpu_design_team02.zip
cd cpu_design_team02

make            # builds ./cpu
./cpu add       # 5 + 7 (C, translated): RAM[0x42] = 12
./cpu mul       # 6 * 7 (C, translated): RAM[0x42] = 42
./cpu exp       # 8^2 (written in our assembly): RAM[0x40] = 64
./cpu fact      # 8!  (C, translated): RAM[0x40] = 40320
```

Without `make`, build with one command:

```bash
gcc -std=c99 -O2 -fno-builtin -fno-stack-protector -Iprograms -o cpu programs/assembler.c programs/cpu.c programs/dump.c programs/util.c programs/programs.c programs/main.c
```

| Command | What it does |
| --- | --- |
| `./cpu <program>` | Memory after load, after **every** instruction, and at the end |
| `./cpu <program> --quiet` | Only the loaded and final memory |
| `./cpu <program> > out.txt` | Save the output to a file |
| `make run` | Run all four programs |
| `make test` | Build and run the unit tests |
| `make traces` | Regenerate the saved outputs in `output/` |

The C library is used for `printf` only. Programs are chosen by name because their assembly text is built into the simulator (`programs/programs.c`; the same text is in the `.asm` files). `-fno-builtin` stops the compiler from turning our own loops into C library calls.

## Memory map

| Segment | Addresses | Holds |
| --- | --- | --- |
| Text | `0x00`–`0x3F` | instructions |
| Data | `0x40`–`0x7F` | `add`, `mul`: a `0x40`, b `0x41`, answer `0x42` · `exp`, `fact`: result `0x40` |
| Heap | `0x80`–`0xBF` | not used |
| Stack | `0xC0`–`0xFF` | SP starts at `0xFF`, grows down |

## Reading the output

Full trace, step 11 of `./cpu fact`:

```
 Step  11 | executed 0x06: JNZ 0x03             (0xB003)
     Addr  Seg    Hex     Binary               ASCII Contents
 PC> 0x03  text   0x1012  0001 0000 0001 0010  |..|  ALU R0, R1, MUL
     0x07  text   0x4040  0100 0000 0100 0000  |@@|  ST 0x40, R0
     0x40  data   0x0000  0000 0000 0000 0000  |..|  0
 R0 =0038  R1 =0006  R2 =0000  R3 =0001 ...
 PC=0x03  IR=0xB003  SP=0xFF  FLAGS: Z=0  N=0  C=0  V=0
 ALU: idle (this instruction did not use the ALU)
```

| Mark / column | Meaning |
| --- | --- |
| `PC>` | Next instruction to be fetched |
| `*` | Cell, register, SP or flag changed by the instruction just executed |
| ASCII | The word's two bytes as characters (`.` = not printable) |
| Contents | Text: decoded instruction · Data/stack: value (and signed value if negative) |
| `ALU:` line | ALU contents for this step: operation, operands A and B, result (or `idle`) |
| Step | 1 step = 1 clock cycle (fetch → decode → execute) |

## Files

| Path | Purpose | Owner |
| --- | --- | --- |
| `programs/isa.h` | Instruction set constants (opcodes, ALU functions, memory map) | Saima |
| `programs/assembler.c`, `.h` | Two-pass assembler: assembly text → 16-bit words in RAM | Saima |
| `programs/util.c`, `.h` | Our own string, number and text helpers (replace the C library) | Saima |
| `programs/programs.c`, `.h` | The assembly programs, stored as strings and looked up by name | Saima |
| `programs/add.c`, `add.asm` | 5 + 7 in C and its hand translation | Anupama |
| `programs/mul.c`, `mul.asm` | 6 × 7 in C and its hand translation | Anupama |
| `programs/exp.asm` | 8² written directly in our assembly | Saima |
| `programs/fact.c`, `fact.asm` | 8! in C and its hand translation | Saima |
| `programs/cpu.c`, `.h` | CPU core: registers, flags, stack, fetch → decode → execute | Anupama |
| `programs/main.c` | Command-line entry point (`./cpu <name>`) | Anupama |
| `programs/dump.c`, `.h` | Memory, register and ALU printouts (hex, binary, ASCII, decoded) | Anupama / Geeshitha |
| `tests/test_cpu.c` | Unit tests for the CPU and all four programs | Anupama |
| `output/*_trace.txt` | Saved output of each program | — |
| `Makefile` | Build, run and test targets | Anupama |
| `docs/diagrams/` | CPU (Excalidraw), instruction-format and fetch-decode-execute diagrams | Team |
| `CPU_Design_Team02.pdf` | Report: CPU diagram, instruction encoding, traces, contributions | Team |
