/* ============================================================================
 *  test_fact_rec.c  —  checks the recursive factorial against docs/EXPECTED_LAYOUT.md
 *  Owner: Saima Ashraf
 * ----------------------------------------------------------------------------
 *  1. The assembler turns fact_rec into exactly these 16 words (worked out by
 *     hand from the encoding table in docs/isa/FINALIZED_ISA.md).
 *  2. At load, n = 5 is already in the data segment.
 *  3. Right after each of the 5 CALLs into fact, the stack holds exactly the
 *     return addresses and saved values listed in the expected-layout file.
 *  4. The result is 120, the stack is empty again, and the run took 49 steps.
 *
 *  Uses no library function except printf.   Run:  make test
 * ==========================================================================*/
#include <stdio.h>      /* printf only */

#include "cpu.h"
#include "programs.h"

static int passed = 0, failed = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (cond) passed++;                                                  \
        else { failed++; printf("  FAIL line %d: %s\n", __LINE__, #cond); }  \
    } while (0)

static CPU cpu;

/* The 16 instruction words, address 0x00..0x0F (encoded by hand). */
static const uint16_t TEXT[16] = {
    0x3140,   /* 0x00 main: LD   R1, [0x40]  */
    0xD004,   /* 0x01       CALL fact (0x04) */
    0x4041,   /* 0x02       ST   0x41, R0    */
    0x0000,   /* 0x03       HALT             */
    0x2201,   /* 0x04 fact: LDI  R2, 1       */
    0x1129,   /* 0x05       ALU  R1, R2, CMP */
    0xA00E,   /* 0x06       JZ   base (0x0E) */
    0xC00E,   /* 0x07       JN   base (0x0E) */
    0xF100,   /* 0x08       PUSH R1          */
    0x81FF,   /* 0x09       ADDI R1, -1      */
    0xD004,   /* 0x0A       CALL fact        */
    0xF101,   /* 0x0B       POP  R1          */
    0x1012,   /* 0x0C       ALU  R0, R1, MUL */
    0xE000,   /* 0x0D       RET              */
    0x2001,   /* 0x0E base: LDI  R0, 1       */
    0xE000    /* 0x0F       RET              */
};

/* Stack cells from the bottom (0xFE) upwards. The 5th call has all nine.
 * Return address 0x02 is main's; 0x0B is "after the recursive CALL".      */
static const uint16_t STACK[9] = {0x02, 5, 0x0B, 4, 0x0B, 3, 0x0B, 2, 0x0B};

int main(void) {
    /* 1. encoding + 2. data at load */
    CHECK(cpu_load(&cpu, program_source("fact_rec")) == 16);
    for (int a = 0; a < 16; a++) CHECK(cpu.ram[a] == TEXT[a]);
    CHECK(cpu.ram[0x40] == 5 && cpu.ram[0x41] == 0);
    CHECK(cpu.sp == 0xFF);

    /* 3. stack right after each CALL into fact */
    StepInfo info;
    int calls = 0, muls = 0;
    const uint16_t want_r0[4] = {2, 6, 24, 120};   /* R0 after each MUL */
    while (!cpu.halted && cpu_step(&cpu, &info) == 0) {
        if (info.word == 0xD004) {                          /* CALL fact          */
            calls++;
            int cells = 2 * calls - 1;                      /* 1, 3, 5, 7, 9      */
            CHECK(cpu.pc == 0x04);
            CHECK(cpu.r[1] == (uint16_t)(6 - calls));       /* k = 5,4,3,2,1      */
            CHECK(cpu.sp == 0xFF - cells);
            for (int j = 0; j < cells; j++) CHECK(cpu.ram[0xFE - j] == STACK[j]);
        }
        if (info.word == 0x1012 && muls < 4) CHECK(cpu.r[0] == want_r0[muls++]);
    }
    CHECK(calls == 5 && muls == 4);

    /* 4. final state */
    CHECK(cpu.halted);
    CHECK(cpu.ram[0x41] == 120 && cpu.r[0] == 120);
    CHECK(cpu.ram[0x40] == 5);
    CHECK(cpu.sp == 0xFF);
    CHECK(cpu.steps == 49);

    printf("fact_rec: %d checks passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
