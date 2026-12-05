/* ============================================================================
 *  assembler.c  —  Team 02 two-pass assembler for our 16-bit ISA
 *  Owner: Saima Ashraf  (implements the finalized encoding table in isa.h)
 * ----------------------------------------------------------------------------
 *  Turns assembly source text into 16-bit machine words.
 *  The only C library call used is printf (for error messages); strings and
 *  numbers are handled by the small helpers in util.c.
 *
 *  Pass 1 : read every line, remember each label -> address (one word/instr).
 *  Pass 2 : encode each instruction to one 16-bit word per isa.h.
 *
 *  Syntax it accepts
 *    - one instruction per line                 e.g.  ALU R0, R1, MUL
 *    - labels end with ':'                      e.g.  loop:  ADDI R1, -1
 *    - comments start with ';'                        LDI R0, 1   ; result
 *    - numbers: decimal, -decimal, or 0xHEX
 *    - memory operands use brackets           e.g.  LDR R2, [R5+3]
 *                                                   STR [R5+3], R2
 *    - jump/CALL target may be a label or a number
 *    - .equ NAME, value  names an address, then LD/ST can use it:
 *                                .equ result, 0x40
 *                                ST   [result], R0
 *    - .word ADDR, value  puts a value in the data or heap area (0x40..0xBF)
 *                         when the program is loaded (a global with a start
 *                         value):                  .word n, 5
 *
 *  Errors (printed with the source line number; assemble() returns -1):
 *    bad register, unknown label, bad ALU function, number out of range,
 *    offset outside 0..15, malformed [reg+off], unknown mnemonic.
 * ==========================================================================*/
#include <stdio.h>      /* printf only: error messages */
#include <stdint.h>     /* uint16_t: a type name, not a function */

#include "isa.h"
#include "assembler.h"
#include "util.h"

/* ---- limits --------------------------------------------------------------*/
#define MAXLINES 512    /* instruction lines kept / symbols stored */
#define MAXLABEL 32     /* longest label or .equ name + 1          */
#define LINELEN  128    /* longest source line + 1                 */

/* ---- symbol table (label or .equ name -> value) --------------------------*/
typedef struct { char name[MAXLABEL]; int value; } Sym;
static Sym g_syms[MAXLINES];
static int g_nsyms;

/* ---- instruction lines kept by pass 1, for pass 2 to encode --------------*/
static char g_line[MAXLINES][LINELEN];
static int  g_srcline[MAXLINES];     /* real source line number of each one */
static int  g_nlines;

/* ---- start values for data/heap cells, set by ".word ADDR, value" --------*/
#define MAXWORDS 64
static int g_waddr[MAXWORDS];
static int g_wval[MAXWORDS];
static int g_nwords;

/* ---------- small helpers -------------------------------------------------*/

/* Remove spaces at both ends of s (in place). */
static void trim(char *s) {
    int n = str_len(s);
    while (n > 0 && is_space(s[n - 1])) s[--n] = '\0';
    int lead = 0;
    while (is_space(s[lead])) lead++;
    if (lead) {
        int i = 0;
        while (s[lead + i]) { s[i] = s[lead + i]; i++; }
        s[i] = '\0';
    }
}

/* Cut off a ';' comment, trim, and return 1 if any text is left. */
static int clean(char *s) {
    for (int i = 0; s[i]; i++)
        if (s[i] == ';') { s[i] = '\0'; break; }
    trim(s);
    return s[0] != '\0';
}

/* Position of the first c in s, or -1. */
static int find_char(const char *s, char c) {
    for (int i = 0; s[i]; i++)
        if (s[i] == c) return i;
    return -1;
}

/* Look up a label / .equ name. Returns 1 and sets *value if found. */
static int find_sym(const char *name, int *value) {
    for (int i = 0; i < g_nsyms; i++)
        if (str_eq(g_syms[i].name, name)) { *value = g_syms[i].value; return 1; }
    return 0;
}

/* Add a name to the symbol table (the caller checked it is new). */
static void add_sym(const char *name, int value) {
    if (g_nsyms >= MAXLINES) return;
    str_copy(g_syms[g_nsyms].name, MAXLABEL, name);
    g_syms[g_nsyms].value = value;
    g_nsyms++;
}

/* Register token "R0".."R15" (also "r3"): 'R' then digits only, value 0..15.
 * Returns the number, or -1 after printing an error. */
static int getreg(const char *t, int lineno) {
    if ((t[0] == 'R' || t[0] == 'r') && is_digit(t[1])) {
        int r = 0, i = 1;
        while (is_digit(t[i]) && r < 100) r = r * 10 + (t[i++] - '0');
        if (t[i] == '\0' && r < NREG) return r;      /* digits only, 0..15 */
    }
    printf("asm: bad register '%s' on line %d\n", t, lineno);
    return -1;
}

/* Value of a number or a known name (.equ / label). 0 on success, -1 + message. */
static int value_of(const char *t, int lineno, int *out) {
    long v;
    if (parse_num(t, &v)) { *out = (int)v; return 0; }
    if (find_sym(t, out)) return 0;
    if (is_digit(t[0]) || t[0] == '-' || t[0] == '+')
        printf("asm: bad number '%s' on line %d\n", t, lineno);
    else
        printf("asm: unknown label '%s' on line %d\n", t, lineno);
    return -1;
}

/* mnemonic -> ALU fn code ; -1 if it is not an ALU function */
static int alu_fn(const char *m) {
    static const char *const NAME[] = {"ADD", "SUB", "MUL", "DIV", "AND",
                                       "OR",  "NOT", "SHL", "SHR", "CMP"};
    static const int CODE[] = {FN_ADD, FN_SUB, FN_MUL, FN_DIV, FN_AND,
                               FN_OR,  FN_NOT, FN_SHL, FN_SHR, FN_CMP};
    for (int i = 0; i < 10; i++)
        if (str_eq(m, NAME[i])) return CODE[i];
    return -1;
}

/* Absolute address operand: "[0x40]", "0x40", "64" or a .equ name.
 * Must end up in 0..255. Returns 0 on success, -1 with a message. */
static int parse_addr(const char *t, int lineno, int *addr) {
    char tmp[MAXLABEL];
    if (t[0] == '[') {                                  /* strip the brackets */
        int end = find_char(t, ']');
        if (end < 0 || t[end + 1] != '\0') {
            printf("asm: missing ']' in '%s' on line %d\n", t, lineno);
            return -1;
        }
        int len = end - 1;
        if (len > MAXLABEL - 1) len = MAXLABEL - 1;
        for (int i = 0; i < len; i++) tmp[i] = t[1 + i];
        tmp[len] = '\0';
    } else {
        str_copy(tmp, MAXLABEL, t);
    }
    trim(tmp);

    int v;
    if (value_of(tmp, lineno, &v) != 0) return -1;
    if (v < 0 || v > 255) {
        printf("asm: address %d out of range 0..255 on line %d\n", v, lineno);
        return -1;
    }
    *addr = v;
    return 0;
}

/* Memory operand "[Rb+off]" or "[Rb]" -> base register + offset (0..15).
 * Returns 0 on success, -1 with a message. */
static int parse_mem(const char *t, int lineno, int *base, int *off) {
    if (t[0] != '[') {
        printf("asm: expected [reg+off], got '%s' on line %d\n", t, lineno);
        return -1;
    }
    int end = find_char(t, ']');
    if (end < 0 || t[end + 1] != '\0') {
        printf("asm: missing ']' in '%s' on line %d\n", t, lineno);
        return -1;
    }
    char inner[MAXLABEL];
    int len = end - 1;
    if (len > MAXLABEL - 1) len = MAXLABEL - 1;
    for (int i = 0; i < len; i++) inner[i] = t[1 + i];   /* text between [ ]  */
    inner[len] = '\0';

    long o = 0;
    int plus = find_char(inner, '+');
    if (plus >= 0) {                                     /* split "Rb" "+off" */
        char offtext[MAXLABEL];
        str_copy(offtext, MAXLABEL, inner + plus + 1);
        trim(offtext);
        if (!parse_num(offtext, &o)) {
            printf("asm: bad offset '%s' on line %d\n", offtext, lineno);
            return -1;
        }
        inner[plus] = '\0';
    }
    trim(inner);

    int b = getreg(inner, lineno);
    if (b < 0) return -1;
    if (o < 0 || o > 15) {
        printf("asm: offset %ld out of range 0..15 on line %d\n", o, lineno);
        return -1;
    }
    *base = b;
    *off = (int)o;
    return 0;
}

/* Split a cleaned line into a mnemonic and up to 3 comma-separated operands.
 * Returns the operand count, or -1 (too many operands). */
static int split_line(const char *line, char *mn, char a[3][MAXLABEL], int lineno) {
    int i = 0, k = 0;
    while (line[i] && !is_space(line[i]) && k < 15) mn[k++] = line[i++];
    mn[k] = '\0';
    while (line[i] && !is_space(line[i])) i++;           /* over-long mnemonic */

    int count = 0;
    while (line[i]) {
        char tok[MAXLABEL];
        int n = 0;
        while (line[i] && line[i] != ',') {              /* one operand        */
            if (n < MAXLABEL - 1) tok[n++] = line[i];
            i++;
        }
        tok[n] = '\0';
        trim(tok);
        if (count == 3) {
            printf("asm: too many operands on line %d\n", lineno);
            return -1;
        }
        str_copy(a[count++], MAXLABEL, tok);
        if (line[i] == ',') i++;                         /* skip the comma     */
    }
    return count;
}

/* ---------- pass 2: encode ONE cleaned instruction line -------------------*/
static int encode(const char *line, int lineno, uint16_t *out) {
    char mn[16], a[3][MAXLABEL];
    a[0][0] = a[1][0] = a[2][0] = '\0';
    if (split_line(line, mn, a, lineno) < 0) return -1;
    const char *a1 = a[0], *a2 = a[1], *a3 = a[2];

    /* ---- zero-operand ---- */
    if (str_eq(mn, "HALT")) { *out = (OP_HALT << 12); return 0; }
    if (str_eq(mn, "RET"))  { *out = (OP_RET  << 12); return 0; }

    /* ---- LDI rd, imm8 : immediate is UNSIGNED 0..255 ---- */
    if (str_eq(mn, "LDI")) {
        int rd = getreg(a1, lineno); if (rd < 0) return -1;
        int v;  if (value_of(a2, lineno, &v) != 0) return -1;
        if (v < 0 || v > 255) {
            printf("asm: LDI immediate %d out of range 0..255 on line %d\n", v, lineno);
            return -1;
        }
        *out = (uint16_t)((OP_LDI << 12) | (rd << 8) | (v & 0xFF));
        return 0;
    }
    /* ---- ADDI rd, imm8 : immediate is SIGNED -128..127 ---- */
    if (str_eq(mn, "ADDI")) {
        int rd = getreg(a1, lineno); if (rd < 0) return -1;
        int v;  if (value_of(a2, lineno, &v) != 0) return -1;
        if (v < -128 || v > 127) {
            printf("asm: ADDI immediate %d out of range -128..127 on line %d\n", v, lineno);
            return -1;
        }
        *out = (uint16_t)((OP_ADDI << 12) | (rd << 8) | (v & 0xFF));
        return 0;
    }
    /* ---- MOV rd, rs ---- */
    if (str_eq(mn, "MOV")) {
        int rd = getreg(a1, lineno), rs = getreg(a2, lineno);
        if (rd < 0 || rs < 0) return -1;
        *out = (uint16_t)((OP_MOV << 12) | (rd << 8) | (rs << 4));
        return 0;
    }
    /* ---- PUSH / POP rd ---- */
    if (str_eq(mn, "PUSH") || str_eq(mn, "POP")) {
        int rd = getreg(a1, lineno); if (rd < 0) return -1;
        int k = str_eq(mn, "PUSH") ? STK_PUSH : STK_POP;
        *out = (uint16_t)((OP_STK << 12) | (rd << 8) | k);
        return 0;
    }
    /* ---- LD rd, [addr8] ---- */
    if (str_eq(mn, "LD")) {
        int rd = getreg(a1, lineno); if (rd < 0) return -1;
        int ad;  if (parse_addr(a2, lineno, &ad) != 0) return -1;
        *out = (uint16_t)((OP_LD << 12) | (rd << 8) | (ad & 0xFF));
        return 0;
    }
    /* ---- ST [addr8], rd  — address first, then the source register,
     *      which is encoded in the rd field (bits 11-8) ---- */
    if (str_eq(mn, "ST")) {
        int rd = getreg(a2, lineno); if (rd < 0) return -1;
        int ad;  if (parse_addr(a1, lineno, &ad) != 0) return -1;
        *out = (uint16_t)((OP_ST << 12) | (rd << 8) | (ad & 0xFF));
        return 0;
    }
    /* ---- LDR rd, [rs+off4]  (M-format) ---- */
    if (str_eq(mn, "LDR")) {
        int rd = getreg(a1, lineno); if (rd < 0) return -1;
        int base, off;  if (parse_mem(a2, lineno, &base, &off) != 0) return -1;
        *out = (uint16_t)((OP_LDR << 12) | (rd << 8) | (base << 4) | (off & 0xF));
        return 0;
    }
    /* ---- STR [rs+off4], rd  (M-format): rd field = data reg, rs field = base ---- */
    if (str_eq(mn, "STR")) {
        int base, off;  if (parse_mem(a1, lineno, &base, &off) != 0) return -1;
        int rd = getreg(a2, lineno); if (rd < 0) return -1;
        *out = (uint16_t)((OP_STR << 12) | (rd << 8) | (base << 4) | (off & 0xF));
        return 0;
    }
    /* ---- ALU rd, rs, FN ---- */
    if (str_eq(mn, "ALU")) {
        int rd = getreg(a1, lineno), rs = getreg(a2, lineno);
        if (rd < 0 || rs < 0) return -1;
        int fn = alu_fn(a3);
        if (fn < 0) { printf("asm: bad ALU fn '%s' on line %d\n", a3, lineno); return -1; }
        *out = (uint16_t)((OP_ALU << 12) | (rd << 8) | (rs << 4) | (fn & 0xF));
        return 0;
    }

    /* ---- jumps / CALL : target is a label or a number, 0..255 ---- */
    int op = -1;
    if      (str_eq(mn, "JMP"))  op = OP_JMP;
    else if (str_eq(mn, "JZ"))   op = OP_JZ;
    else if (str_eq(mn, "JNZ"))  op = OP_JNZ;
    else if (str_eq(mn, "JN"))   op = OP_JN;
    else if (str_eq(mn, "CALL")) op = OP_CALL;
    if (op >= 0) {
        int t;
        if (value_of(a1, lineno, &t) != 0) return -1;
        if (t < 0 || t > 255) {
            printf("asm: jump target %d out of range 0..255 on line %d\n", t, lineno);
            return -1;
        }
        *out = (uint16_t)((op << 12) | (t & 0xFF));
        return 0;
    }

    printf("asm: unknown mnemonic '%s' on line %d\n", mn, lineno);
    return -1;
}

/* ---------- public entry point --------------------------------------------*/
int assemble(const char *source, uint16_t *ram, int ram_words) {
    char buf[LINELEN];
    g_nlines = 0;
    g_nsyms = 0;
    g_nwords = 0;

    /* ---- pass 1: collect labels and keep the real instruction lines ---- */
    int addr = 0;          /* address the next instruction will get          */
    int srcno = 0;         /* real line number in the source text            */
    int pos = 0;           /* read position in source                        */

    while (source[pos]) {
        /* copy one line of the source into buf */
        int n = 0, too_long = 0;
        while (source[pos] && source[pos] != '\n') {
            if (n < LINELEN - 1) buf[n++] = source[pos]; else too_long = 1;
            pos++;
        }
        if (source[pos] == '\n') pos++;
        buf[n] = '\0';
        srcno++;                                   /* counts EVERY line      */
        if (too_long) {
            printf("asm: line %d is longer than %d characters\n", srcno, LINELEN - 1);
            return -1;
        }
        if (!clean(buf)) continue;                 /* blank / comment-only   */
        if (g_nlines >= MAXLINES - 1) {
            printf("asm: too many lines (max %d) at line %d\n", MAXLINES - 1, srcno);
            return -1;
        }

        /* .equ NAME, value  -> names a constant; emits no word */
        if (buf[0] == '.' && buf[1] == 'e' && buf[2] == 'q' && buf[3] == 'u' &&
            is_space(buf[4])) {
            char word[16], parts[3][MAXLABEL];     /* ".equ", then NAME, value */
            parts[0][0] = parts[1][0] = parts[2][0] = '\0';
            long v;
            int cnt = split_line(buf, word, parts, srcno);
            if (cnt != 2 || parts[0][0] == '\0' || !parse_num(parts[1], &v)) {
                printf("asm: bad .equ (use: .equ NAME, value) on line %d\n", srcno);
                return -1;
            }
            int existing;
            if (find_sym(parts[0], &existing)) {
                printf("asm: label '%s' defined more than once on line %d\n", parts[0], srcno);
                return -1;
            }
            add_sym(parts[0], (int)v);
            continue;
        }

        /* .word ADDR, value  -> start value for a data/heap cell; emits no word */
        if (buf[0] == '.' && buf[1] == 'w' && buf[2] == 'o' && buf[3] == 'r' &&
            buf[4] == 'd' && is_space(buf[5])) {
            char word[16], parts[3][MAXLABEL];
            parts[0][0] = parts[1][0] = parts[2][0] = '\0';
            int cnt = split_line(buf, word, parts, srcno);
            int wa, wv;
            if (cnt != 2 || value_of(parts[0], srcno, &wa) != 0 ||
                value_of(parts[1], srcno, &wv) != 0) {
                printf("asm: bad .word (use: .word ADDR, value) on line %d\n", srcno);
                return -1;
            }
            if (wa < DATA_BASE || wa >= STACK_BASE) {
                printf("asm: .word address %d must be in 0x%02X..0x%02X on line %d\n",
                       wa, DATA_BASE, STACK_BASE - 1, srcno);
                return -1;
            }
            if (wv < -32768 || wv > 65535) {
                printf("asm: .word value %d does not fit in 16 bits on line %d\n", wv, srcno);
                return -1;
            }
            if (g_nwords >= MAXWORDS) {
                printf("asm: too many .word lines (max %d) at line %d\n", MAXWORDS, srcno);
                return -1;
            }
            g_waddr[g_nwords] = wa;
            g_wval[g_nwords] = wv;
            g_nwords++;
            continue;
        }

        int colon = find_char(buf, ':');
        char *code = buf;                          /* the instruction part   */
        if (colon >= 0) {                          /* a label is defined     */
            buf[colon] = '\0';
            trim(buf);                             /* drop space before ':'  */
            int existing;
            if (find_sym(buf, &existing)) {        /* reject a repeated label */
                printf("asm: label '%s' defined more than once on line %d\n", buf, srcno);
                return -1;
            }
            add_sym(buf, addr);
            code = buf + colon + 1;                /* code after the label?  */
            if (!clean(code)) continue;            /* label-only line        */
        }
        g_srcline[g_nlines] = srcno;
        str_copy(g_line[g_nlines], LINELEN, code);
        g_nlines++;
        addr++;
    }

    if (g_nlines > ram_words) {
        printf("asm: program too big (%d words > %d)\n", g_nlines, ram_words);
        return -1;
    }

    /* ---- pass 2: encode every kept line ---- */
    for (int i = 0; i < g_nlines; i++) {
        uint16_t word;
        if (encode(g_line[i], g_srcline[i], &word) != 0) return -1;
        ram[i] = word;
    }

    /* ---- place the .word start values in the data / heap area ---- */
    for (int i = 0; i < g_nwords; i++)
        if (g_waddr[i] < ram_words) ram[g_waddr[i]] = (uint16_t)(g_wval[i] & 0xFFFF);
    return g_nlines;
}
