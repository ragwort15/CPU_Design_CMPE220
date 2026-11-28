/* ============================================================================
 *  fact_rec.c  —  recursive factorial: fact(5) = 120
 *  CMPE 220 Team 02 — Program Layout & Execution
 *
 *  Written in C, then hand-translated to fact_rec.asm (see
 *  docs/TRANSLATION_fact_rec.md for the line-by-line table).
 *
 *  Memory layout of this program (see docs/EXPECTED_LAYOUT.md):
 *    text  0x00..0x3F   the 16 instruction words
 *    data  0x40..0x7F   n (0x40) and result (0x41)
 *    heap  0x80..0xBF   not used by this program
 *    stack 0xC0..0xFF   return addresses and saved values of k
 *
 *  Expected result: result = 120  (0x0078)
 * ==========================================================================*/

int n = 5;          /* global, DATA segment 0x40, starts at 5                  */
int result;         /* global, DATA segment 0x41                               */

/* Recursive factorial: k! = k * (k-1)!, with 1! = 1.
 * Argument k arrives in R1, the answer goes back in R0. */
int fact(int k)
{
    if (k <= 1)             /* base case: stop recursing                       */
        return 1;
    return k * fact(k - 1); /* k is saved on the STACK across the call         */
}

int main(void)
{
    result = fact(n);       /* 5 calls: fact(5), fact(4), fact(3), fact(2), fact(1) */
    return 0;
}
