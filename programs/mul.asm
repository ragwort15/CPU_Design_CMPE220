; ===========================================================================
;  mul.asm  —  multiply two numbers: 6 * 7 = 42, hand-translated from mul.c
;
;  C source (mul.c):
;      int a = 6;  int b = 7;  int product;
;      int main(void){ product = a * b; return 0; }
;
;  Registers: R0 = a, then the product; R1 = b
;  Memory:    a = RAM[0x40], b = RAM[0x41], product = RAM[0x42]
; ===========================================================================
        .equ a,   0x40
        .equ b,   0x41
        .equ product, 0x42
        .word a, 6           ; global a = 6 in the DATA segment
        .word b, 7           ; global b = 7 in the DATA segment

        LD   R0, [a]        ; R0 = a
        LD   R1, [b]        ; R1 = b
        ALU  R0, R1, MUL    ; R0 = a * b
        ST   [product], R0 ; product = R0  (42)
        HALT                ; stop
