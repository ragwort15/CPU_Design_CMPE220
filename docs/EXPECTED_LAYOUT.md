# Expected layout — `fact_rec` (fact(5) = 120)

Answer key for the Program Layout & Execution simulator output. Every value was worked out by hand from
`programs/fact_rec.asm` and is checked by `tests/test_fact_rec.c` (`make test`).
Run it with `./cpu fact_rec`.

**Memory map:** text `0x00–0x3F` · data `0x40–0x7F` · heap `0x80–0xBF` · stack `0xC0–0xFF` (SP starts at `0xFF`, grows down)

## Text segment (the same in all 7 views)

| Addr | Binary | Hex | Instruction | Label |
|------|--------|-----|-------------|-------|
| 0x00 | 0011 0001 0100 0000 | 3140 | `LD R1, [0x40]` | `main` |
| 0x01 | 1101 0000 0000 0100 | D004 | `CALL 0x04` | |
| 0x02 | 0100 0000 0100 0001 | 4041 | `ST 0x41, R0` | |
| 0x03 | 0000 0000 0000 0000 | 0000 | `HALT` | |
| 0x04 | 0010 0010 0000 0001 | 2201 | `LDI R2, 1` | `fact` |
| 0x05 | 0001 0001 0010 1001 | 1129 | `ALU R1, R2, CMP` | |
| 0x06 | 1010 0000 0000 1110 | A00E | `JZ 0x0E` | |
| 0x07 | 1100 0000 0000 1110 | C00E | `JN 0x0E` | |
| 0x08 | 1111 0001 0000 0000 | F100 | `PUSH R1` | |
| 0x09 | 1000 0001 1111 1111 | 81FF | `ADDI R1, -1` | |
| 0x0A | 1101 0000 0000 0100 | D004 | `CALL 0x04` | |
| 0x0B | 1111 0001 0000 0001 | F101 | `POP R1` | |
| 0x0C | 0001 0000 0001 0010 | 1012 | `ALU R0, R1, MUL` | |
| 0x0D | 1110 0000 0000 0000 | E000 | `RET` | |
| 0x0E | 0010 0000 0000 0001 | 2001 | `LDI R0, 1` | `base` |
| 0x0F | 1110 0000 0000 0000 | E000 | `RET` | |

16 words. The heap is not used: it is empty (all zero) in every view.

## The 7 views

A view is taken (1) at load, (2–6) right after each of the 5 `CALL fact` instructions has run,
and (7) after `HALT`. "Step" = number of instructions executed so far.

| # | When | Step | PC | SP | R0 | R1 | Data 0x40 (n) | Data 0x41 (result) |
|---|------|------|----|----|----|----|---------------|--------------------|
| 1 | Load | 0 | 0x00 | 0xFF | 0x0000 | 0x0000 | 5 | 0 |
| 2 | Call 1: `fact(5)` | 2 | 0x04 | 0xFE | 0x0000 | 0x0005 | 5 | 0 |
| 3 | Call 2: `fact(4)` | 9 | 0x04 | 0xFC | 0x0000 | 0x0004 | 5 | 0 |
| 4 | Call 3: `fact(3)` | 16 | 0x04 | 0xFA | 0x0000 | 0x0003 | 5 | 0 |
| 5 | Call 4: `fact(2)` | 23 | 0x04 | 0xF8 | 0x0000 | 0x0002 | 5 | 0 |
| 6 | Call 5: `fact(1)` | 30 | 0x04 | 0xF6 | 0x0000 | 0x0001 | 5 | 0 |
| 7 | End (after HALT) | 49 | 0x04 | 0xFF | 0x0078 (120) | 0x0005 | 5 | **120** |

## Stack contents in each view (live cells only, from SP up to 0xFE)

| Addr | View 1 Load | View 2 fact(5) | View 3 fact(4) | View 4 fact(3) | View 5 fact(2) | View 6 fact(1) | View 7 End | Meaning |
|------|---|---|---|---|---|---|---|---|
| 0xF6 | | | | | | **0x000B** | | return addr after `CALL` (into fact(2)) |
| 0xF7 | | | | | | 2 | | saved k of fact(2) |
| 0xF8 | | | | | **0x000B** | 0x000B | | return addr (into fact(3)) |
| 0xF9 | | | | | 3 | 3 | | saved k of fact(3) |
| 0xFA | | | | **0x000B** | 0x000B | 0x000B | | return addr (into fact(4)) |
| 0xFB | | | | 4 | 4 | 4 | | saved k of fact(4) |
| 0xFC | | | **0x000B** | 0x000B | 0x000B | 0x000B | | return addr (into fact(5)) |
| 0xFD | | | 5 | 5 | 5 | 5 | | saved k of fact(5) |
| 0xFE | | **0x0002** | 0x0002 | 0x0002 | 0x0002 | 0x0002 | | return addr into `main` |
| 0xFF | — | — | — | — | — | — | — | not used (SP starts here) |

Bold = the cell pushed most recently (SP points to it). An empty cell means "not on the stack in that view".
In view 7 the stack is empty (SP = 0xFF). The old values are still in RAM below SP but are no longer
part of the stack, so the simulator does not show them.

**Stack size:** 1 return address + 4 × (saved k + return address) = 9 words at the deepest point (0xF6–0xFE).

## Returning (unwinding) — R0 after each `ALU R0, R1, MUL`

| Returning from | Returns to | POP gives R1 | R0 after MUL | Step |
|----------------|-----------|--------------|--------------|------|
| `fact(1)` (base case: `LDI R0, 1`) | fact(2) | | 1 | 34 |
| `fact(2)` | fact(3) | 2 | 2 × 1 = **2** | 37 |
| `fact(3)` | fact(4) | 3 | 3 × 2 = **6** | 40 |
| `fact(4)` | fact(5) | 4 | 4 × 6 = **24** | 43 |
| `fact(5)` | `main` (0x02) | 5 | 5 × 24 = **120** | 46 |

Then `ST 0x41, R0` (step 48) writes 120 to data cell `0x41` and `HALT` (step 49) stops the CPU.

## Flags (for reference)

Views 2–6: Z = 0, N = 0 (the last flag-setting instruction before each call is `ADDI R1, -1`, which gives a non-zero positive k).
View 1 (load): all flags 0.
