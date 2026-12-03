/* ============================================================================
 *  add.c  —  add two numbers: 5 + 7 = 12
 *  CMPE 220 Team 02 — written in C, then hand-translated to add.asm.
 *
 *  a and b are globals, so they sit in the DATA segment (0x40, 0x41)
 *  and the answer is stored to 0x42.
 *
 *  Expected result: sum = 12  (0x000C)
 * ==========================================================================*/
int a = 5;      /* DATA 0x40 */
int b = 7;      /* DATA 0x41 */
int sum;        /* DATA 0x42 */

int main(void)
{
    sum = a + b;   /* LD R0,[a]  LD R1,[b]  ALU ADD  ST [sum],R0 */
    return 0;
}
