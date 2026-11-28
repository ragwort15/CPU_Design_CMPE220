/* ============================================================================
 *  util.h  —  tiny helpers written by us, so the project needs no C library
 *             functions except printf (used only to print memory and messages)
 * ----------------------------------------------------------------------------
 *  Course rule: "no library functions except for printing memory contents".
 *  So we do not call strcmp, strlen, memset, strtol, snprintf, fopen, ...
 *  Everything below is plain C that you can read top to bottom.
 *
 *    1. String helpers   str_eq, str_len, str_copy, str_contains
 *    2. Character tests  is_digit, is_space
 *    3. Number parsing   parse_num  ("42", "-1", "0x40")
 *    4. Text builder     builds a string piece by piece (replaces snprintf)
 * ==========================================================================*/
#ifndef UTIL_H
#define UTIL_H

/* ---- 1. strings ----------------------------------------------------------*/
int  str_eq(const char *a, const char *b);        /* 1 if both strings match      */
int  str_len(const char *s);                      /* characters before the '\0'   */
void str_copy(char *dst, int cap, const char *s); /* copy, never past cap chars   */
int  str_contains(const char *s, const char *sub);/* 1 if sub appears inside s    */

/* ---- 2. characters -------------------------------------------------------*/
int is_digit(char c);                             /* '0'..'9'                     */
int is_space(char c);                             /* space, tab, \r, \n           */

/* ---- 3. numbers ----------------------------------------------------------*/
/* Read a whole number: decimal ("42", "-1") or hex ("0x40").
 * Returns 1 and sets *out on success; returns 0 if s is not exactly a number. */
int parse_num(const char *s, long *out);

/* ---- 4. text builder -----------------------------------------------------*/
/* A Text writes into a char array you own. It always keeps the array a valid
 * '\0'-terminated string and silently stops if the array is full.             */
typedef struct {
    char *buf;      /* where the text goes   */
    int   cap;      /* size of buf           */
    int   len;      /* characters so far     */
} Text;

void text_init(Text *t, char *buf, int cap);      /* start empty                  */
void text_str(Text *t, const char *s);            /* append a string              */
void text_dec(Text *t, long v);                   /* append a decimal number      */
void text_hex(Text *t, unsigned long v, int min_digits); /* append HEX, zero padded */

#endif /* UTIL_H */
