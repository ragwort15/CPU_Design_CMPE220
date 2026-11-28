# C ↔ Assembly side-by-side — `fact_rec.c` → `fact_rec.asm` (fact(5) = 120)

**Register map:** `R0` = return value · `R1` = argument k · `R2` = constant 1
**Calling convention:** argument in `R1`, result in `R0`; `CALL` pushes the return address; `fact` `PUSH`es k before the recursive call and `POP`s it back before multiplying.
**Data segment:** `n` = `0x40` (starts at 5, set by `.word`), `result` = `0x41`.

## `main`

| Addr | C source | Assembly (our ISA) | Hex | What it does |
|------|----------|--------------------|-----|--------------|
| 0x00 | `result = fact(n);` (read n) | `main: LD R1, [n]` | 3140 | R1 = n (argument) |
| 0x01 | `result = fact(n);` (call) | `CALL fact` | D004 | push return address 0x02, jump to 0x04 |
| 0x02 | `result = fact(n);` (store) | `ST [result], R0` | 4041 | RAM[0x41] = R0 |
| 0x03 | `return 0;` | `HALT` | 0000 | stop |

## `fact`

| Addr | C source | Assembly (our ISA) | Hex | What it does |
|------|----------|--------------------|-----|--------------|
| 0x04 | `if (k <= 1)` | `fact: LDI R2, 1` | 2201 | R2 = 1 |
| 0x05 | `if (k <= 1)` | `ALU R1, R2, CMP` | 1129 | compare k with 1 (Z if equal, N if less) |
| 0x06 | `if (k <= 1)` | `JZ base` | A00E | k == 1 → go to base case |
| 0x07 | `if (k <= 1)` | `JN base` | C00E | k < 1 → go to base case |
| 0x08 | *(k is needed after the call)* | `PUSH R1` | F100 | save k on the stack |
| 0x09 | `fact(k - 1)` | `ADDI R1, -1` | 81FF | k = k − 1 |
| 0x0A | `fact(k - 1)` | `CALL fact` | D004 | recursive call; R0 = fact(k − 1) |
| 0x0B | *(get k back)* | `POP R1` | F101 | restore the saved k |
| 0x0C | `k * fact(k - 1)` | `ALU R0, R1, MUL` | 1012 | R0 = fact(k − 1) × k |
| 0x0D | `return …;` | `RET` | E000 | pop return address, jump back |
| 0x0E | `return 1;` | `base: LDI R0, 1` | 2001 | R0 = 1 |
| 0x0F | `return 1;` | `RET` | E000 | pop return address, jump back |

## Globals (data segment)

| C source | Assembly | What it does |
|----------|----------|--------------|
| `int n = 5;` | `.word n, 5` (with `.equ n, 0x40`) | RAM[0x40] = 5 when the program is loaded |
| `int result;` | `.equ result, 0x41` | RAM[0x41] is the result cell (starts at 0) |

Diagram of the stack: `docs/diagrams/fig4_stack_frames.png`. Expected memory in every view: `docs/EXPECTED_LAYOUT.md`.
