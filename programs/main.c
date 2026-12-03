/* ============================================================================
 *  main.c  —  command-line entry point for the Team 02 CPU simulator
 *  Owner: Anupama Singh
 * ----------------------------------------------------------------------------
 *  ./cpu exp                 full trace: RAM after every instruction
 *  ./cpu fact --quiet        only the loaded and final RAM
 *  ./cpu fact --max-steps 500
 *
 *  The program is chosen by NAME (add, mul, exp, fact): the assembly text is built into
 *  the simulator (programs.c) because we may not use library file functions.
 *  Output and messages use printf only.
 * ==========================================================================*/
#include <stdio.h>      /* printf only */

#include "cpu.h"
#include "dump.h"
#include "programs.h"
#include "util.h"

static void usage(const char *self) {
    printf("usage: %s <program> [--quiet] [--max-steps N]\n", self);
    printf("  programs:     ");
    for (int i = 0; i < program_count(); i++) printf("%s ", program_name(i));
    printf("\n");
    printf("  --quiet        print only the loaded and final memory\n");
    printf("  --max-steps N  stop after N instructions (default 10000)\n");
}

int main(int argc, char **argv) {
    const char *name = 0;
    int quiet = 0;
    long max_steps = 10000;

    for (int i = 1; i < argc; i++) {
        if (str_eq(argv[i], "--quiet")) {
            quiet = 1;
        } else if (str_eq(argv[i], "--max-steps") && i + 1 < argc) {
            if (!parse_num(argv[++i], &max_steps)) { usage(argv[0]); return 2; }
        } else if (argv[i][0] == '-' || name) {
            usage(argv[0]);
            return 2;
        } else {
            name = argv[i];
        }
    }
    if (!name) { usage(argv[0]); return 2; }

    const char *source = program_source(name);
    if (!source) {
        printf("Error: no program named '%s'\n", name);
        usage(argv[0]);
        return 2;
    }

    static CPU cpu;                    /* static: keeps the 256-word RAM off the stack */
    if (cpu_load(&cpu, source) < 0) {
        printf("Error: %s\n", cpu.error);
        return 1;
    }

    dump_loaded(&cpu, name);           /* full trace: every instruction */
    if (cpu_run(&cpu, max_steps, quiet ? 0 : dump_step) < 0) {
        printf("CPU error at step %ld: %s\n", cpu.steps + 1, cpu.error);
        return 1;
    }
    dump_final(&cpu);
    return 0;
}
