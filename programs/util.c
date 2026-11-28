/* ============================================================================
 *  util.c  —  helpers that replace the C library (see util.h)
 * ==========================================================================*/
#include "util.h"

/* ---- 1. strings ----------------------------------------------------------*/

int str_eq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;                       /* equal only if both ended together */
}

int str_len(const char *s) {
    int n = 0;
    while (s[n]) n++;
    return n;
}

void str_copy(char *dst, int cap, const char *s) {
    int i = 0;
    while (i < cap - 1 && s[i]) { dst[i] = s[i]; i++; }
    if (cap > 0) dst[i] = '\0';
}

int str_contains(const char *s, const char *sub) {
    for (; *s; s++) {                      /* try every starting position */
        int k = 0;
        while (sub[k] && s[k] == sub[k]) k++;
        if (!sub[k]) return 1;
    }
    return *sub == '\0';
}

/* ---- 2. characters -------------------------------------------------------*/

int is_digit(char c) { return c >= '0' && c <= '9'; }

int is_space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

/* ---- 3. numbers ----------------------------------------------------------*/

/* value of one digit in the given base, or -1 if the character is not a digit */
static int digit_value(char c, int base) {
    int d;
    if (c >= '0' && c <= '9')      d = c - '0';
    else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
    else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
    else return -1;
    return d < base ? d : -1;
}

int parse_num(const char *s, long *out) {
    int neg = 0, base = 10;
    if (*s == '-') { neg = 1; s++; }
    else if (*s == '+') { s++; }

    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) { base = 16; s += 2; }

    if (digit_value(*s, base) < 0) return 0;          /* need at least one digit */
    long v = 0;
    while (*s) {
        int d = digit_value(*s, base);
        if (d < 0) return 0;                          /* junk after the digits   */
        v = v * base + d;
        if (v > 0x7FFFFFFL) return 0;                 /* absurdly large: reject  */
        s++;
    }
    *out = neg ? -v : v;
    return 1;
}

/* ---- 4. text builder -----------------------------------------------------*/

void text_init(Text *t, char *buf, int cap) {
    t->buf = buf;
    t->cap = cap;
    t->len = 0;
    if (cap > 0) buf[0] = '\0';
}

static void text_char(Text *t, char c) {
    if (t->len < t->cap - 1) {                        /* keep room for the '\0' */
        t->buf[t->len++] = c;
        t->buf[t->len] = '\0';
    }
}

void text_str(Text *t, const char *s) {
    while (*s) text_char(t, *s++);
}

void text_dec(Text *t, long v) {
    char digits[24];
    int n = 0;
    unsigned long m;
    if (v < 0) { text_char(t, '-'); m = (unsigned long)(-(v + 1)) + 1UL; }
    else       { m = (unsigned long)v; }
    do { digits[n++] = (char)('0' + m % 10); m /= 10; } while (m);
    while (n) text_char(t, digits[--n]);              /* digits came out reversed */
}

void text_hex(Text *t, unsigned long v, int min_digits) {
    char digits[24];
    int n = 0;
    do { digits[n++] = "0123456789ABCDEF"[v & 0xF]; v >>= 4; } while (v);
    for (int pad = n; pad < min_digits; pad++) text_char(t, '0');
    while (n) text_char(t, digits[--n]);
}
