/* ============================================================================
 *  assembler.h  —  Team 02 two-pass assembler (owner: Saima Ashraf)
 * ----------------------------------------------------------------------------
 *  Turns assembly SOURCE TEXT (a '\0'-terminated string) into 16-bit machine
 *  words. It never opens a file: the programs live inside the program as
 *  strings (see programs.c), because the course allows no library functions
 *  except printing.
 *
 *  Returns the number of words written to ram[0..], or -1 after printing a
 *  message that names the source line. Nothing is kept on error.
 * ==========================================================================*/
#ifndef ASSEMBLER_H
#define ASSEMBLER_H

#include <stdint.h>

int assemble(const char *source, uint16_t *ram, int ram_words);

#endif /* ASSEMBLER_H */
