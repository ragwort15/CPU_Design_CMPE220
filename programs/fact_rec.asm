; ===========================================================================
;  fact_rec.asm  —  recursive factorial, hand-translated from fact_rec.c
;
;  C source (fact_rec.c):
;      int n = 5;   int result;
;      int fact(int k){ if (k <= 1) return 1; return k * fact(k - 1); }
;      int main(void){ result = fact(n); return 0; }
;
;  Calling convention:
;      argument k  -> R1          return value -> R0
;      CALL pushes the return address on the stack
;      fact PUSHes k before recursing and POPs it back before it multiplies
;  Registers: R0 = return value, R1 = k, R2 = constant 1
;  Memory:    n = RAM[0x40] (starts at 5), result = RAM[0x41]
; ===========================================================================
        .equ n,      0x40
        .equ result, 0x41
        .word n, 5          ; global n starts as 5 in the DATA segment

main:   LD   R1, [n]        ; k = n                      (argument in R1)
        CALL fact           ; R0 = fact(k)               (pushes return address)
        ST   [result], R0   ; result = R0
        HALT                ; stop

fact:   LDI  R2, 1          ; R2 = 1
        ALU  R1, R2, CMP    ; compare k with 1  (Z if k == 1, N if k < 1)
        JZ   base           ; k == 1  -> base case
        JN   base           ; k <  1  -> base case
        PUSH R1             ; save k on the stack
        ADDI R1, -1         ; k = k - 1
        CALL fact           ; R0 = fact(k - 1)           (recursive call)
        POP  R1             ; get the saved k back
        ALU  R0, R1, MUL    ; R0 = fact(k - 1) * k
        RET                 ; return R0 to the caller

base:   LDI  R0, 1          ; return value = 1
        RET                 ; return to the caller
