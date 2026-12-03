/* ============================================================================
 *  programs.c  —  the sample programs, stored as assembly text
 * ----------------------------------------------------------------------------
 *  The course allows no library functions except printing, so the simulator
 *  cannot open .asm files. Each program is kept here as a C string instead and
 *  handed to the assembler. The text is identical to programs/add.asm, mul.asm,
 *  exp.asm and fact.asm, which are kept beside it for
 *  easy reading: if you change one, change the other.
 *
 *  To add a program: write its string below and add a line to PROGRAMS[].
 * ==========================================================================*/
#include "programs.h"
#include "util.h"

/* ---- 8 squared, written directly in assembly (programs/exp.asm) ---------*/
static const char EXP_SOURCE[] =
    "; ===========================================================================\n"
    ";  exp.asm  —  8 squared (8^2 = 64), written DIRECTLY in our assembly\n"
    ";  Method: repeated addition. 64 = 8 + 8 + ... (eight times).\n"
    ";  Registers: R0 = accumulator, R1 = base (8), R2 = loop counter\n"
    "; ===========================================================================\n"
    "        LDI  R0, 0          ; acc   = 0\n"
    "        LDI  R1, 8          ; base  = 8\n"
    "        LDI  R2, 8          ; count = 8\n"
    "loop:   ALU  R0, R1, ADD    ; acc  += base           (R0 = R0 + R1)\n"
    "        ADDI R2, -1         ; count-- ; sets Z when count reaches 0\n"
    "        JNZ  loop           ; repeat while count != 0\n"
    "        ST   0x40, R0       ; store result (64) into data segment word 0x40\n"
    "        HALT                ; stop\n"
    ;

/* ---- 8 factorial, hand-translated from fact.c (programs/fact.asm) -------*/
static const char FACT_SOURCE[] =
    "; ===========================================================================\n"
    ";  fact.asm  —  8! = 40320, hand-translated from fact.c (iterative)\n"
    ";\n"
    ";  C source (fact.c):\n"
    ";      int main(void){\n"
    ";          int result = 1;\n"
    ";          for (int i = 8; i > 1; i--)   // multiply 8*7*6*...*2\n"
    ";              result = result * i;\n"
    ";          return result;                // 40320\n"
    ";      }\n"
    ";\n"
    ";  Registers: R0 = result, R1 = i (loop var), R3 = constant 1 (loop bound)\n"
    "; ===========================================================================\n"
    "        LDI  R0, 1          ; result = 1\n"
    "        LDI  R1, 8          ; i      = 8\n"
    "        LDI  R3, 1          ; const  = 1  (compare i against this)\n"
    "loop:   ALU  R0, R1, MUL    ; result = result * i     (R0 = R0 * R1)\n"
    "        ADDI R1, -1         ; i--\n"
    "        ALU  R1, R3, CMP    ; compare i with 1  -> sets Z when i == 1\n"
    "        JNZ  loop           ; repeat while i != 1\n"
    "        ST   0x40, R0       ; store result (40320) into data segment word 0x40\n"
    "        HALT                ; stop\n"
    ;

/* ---- add two numbers: 5 + 7 = 12, hand-translated from add.c (programs/add.asm) */
static const char ADD_SOURCE[] =
    "; ===========================================================================\n"
    ";  add.asm  —  add two numbers: 5 + 7 = 12, hand-translated from add.c\n"
    ";\n"
    ";  C source (add.c):\n"
    ";      int a = 5;  int b = 7;  int sum;\n"
    ";      int main(void){ sum = a + b; return 0; }\n"
    ";\n"
    ";  Registers: R0 = a, then the sum; R1 = b\n"
    ";  Memory:    a = RAM[0x40], b = RAM[0x41], sum = RAM[0x42]\n"
    "; ===========================================================================\n"
    "        .equ a,   0x40\n"
    "        .equ b,   0x41\n"
    "        .equ sum, 0x42\n"
    "        .word a, 5           ; global a = 5 in the DATA segment\n"
    "        .word b, 7           ; global b = 7 in the DATA segment\n"
    "\n"
    "        LD   R0, [a]        ; R0 = a\n"
    "        LD   R1, [b]        ; R1 = b\n"
    "        ALU  R0, R1, ADD    ; R0 = a + b\n"
    "        ST   [sum], R0     ; sum = R0  (12)\n"
    "        HALT                ; stop\n"
    ;

/* ---- multiply two numbers: 6 * 7 = 42, hand-translated from mul.c (programs/mul.asm) */
static const char MUL_SOURCE[] =
    "; ===========================================================================\n"
    ";  mul.asm  —  multiply two numbers: 6 * 7 = 42, hand-translated from mul.c\n"
    ";\n"
    ";  C source (mul.c):\n"
    ";      int a = 6;  int b = 7;  int product;\n"
    ";      int main(void){ product = a * b; return 0; }\n"
    ";\n"
    ";  Registers: R0 = a, then the product; R1 = b\n"
    ";  Memory:    a = RAM[0x40], b = RAM[0x41], product = RAM[0x42]\n"
    "; ===========================================================================\n"
    "        .equ a,   0x40\n"
    "        .equ b,   0x41\n"
    "        .equ product, 0x42\n"
    "        .word a, 6           ; global a = 6 in the DATA segment\n"
    "        .word b, 7           ; global b = 7 in the DATA segment\n"
    "\n"
    "        LD   R0, [a]        ; R0 = a\n"
    "        LD   R1, [b]        ; R1 = b\n"
    "        ALU  R0, R1, MUL    ; R0 = a * b\n"
    "        ST   [product], R0 ; product = R0  (42)\n"
    "        HALT                ; stop\n"
    ;

static const struct { const char *name; const char *source; } PROGRAMS[] = {
    {"add",  ADD_SOURCE},
    {"mul",  MUL_SOURCE},
    {"exp",  EXP_SOURCE},
    {"fact", FACT_SOURCE},
};
#define NPROGRAMS ((int)(sizeof PROGRAMS / sizeof PROGRAMS[0]))

int program_count(void) { return NPROGRAMS; }

const char *program_name(int i) { return PROGRAMS[i].name; }

const char *program_source(const char *name) {
    for (int i = 0; i < NPROGRAMS; i++)
        if (str_eq(PROGRAMS[i].name, name)) return PROGRAMS[i].source;
    return 0;                                   /* no such program */
}
