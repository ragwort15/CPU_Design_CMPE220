/* ============================================================================
 *  mul.c  —  multiply two numbers: 6 * 7 = 42
 *  CMPE 220 Team 02 — written in C, then hand-translated to mul.asm.
 *
 *  a and b are globals, so they sit in the DATA segment (0x40, 0x41)
 *  and the answer is stored to 0x42.
 *
 *  Expected result: product = 42  (0x002A)
 * ==========================================================================*/
int a = 6;      /* DATA 0x40 */
int b = 7;      /* DATA 0x41 */
int product;    /* DATA 0x42 */

int main(void)
{
    product = a * b;   /* LD R0,[a]  LD R1,[b]  ALU MUL  ST [product],R0 */
    return 0;
}
