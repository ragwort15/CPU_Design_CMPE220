; ===========================================================================
;  add.asm  —  add two numbers: 5 + 7 = 12, hand-translated from add.c
;
;  C source (add.c):
;      int a = 5;  int b = 7;  int sum;
;      int main(void){ sum = a + b; return 0; }
;
;  Registers: R0 = a, then the sum; R1 = b
;  Memory:    a = RAM[0x40], b = RAM[0x41], sum = RAM[0x42]
; ===========================================================================
        .equ a,   0x40
        .equ b,   0x41
        .equ sum, 0x42
        .word a, 5           ; global a = 5 in the DATA segment
        .word b, 7           ; global b = 7 in the DATA segment

        LD   R0, [a]        ; R0 = a
        LD   R1, [b]        ; R1 = b
        ALU  R0, R1, ADD    ; R0 = a + b
        ST   [sum], R0     ; sum = R0  (12)
        HALT                ; stop
