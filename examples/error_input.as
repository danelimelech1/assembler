; Error examples - this file contains intentional syntax errors

; Error 1: unknown instruction
badop r1, r2

; Error 2: wrong number of operands for mov
mov r1

; Error 3: invalid addressing mode (lea requires direct source)
lea #5, r3

; Error 4: undefined label used as operand
mov UNDEFINED, r0

; Error 5: duplicate label definition
MYLABEL: add r1, r2
MYLABEL: sub r3, r4

; Error 6: invalid immediate value
add #abc, r1

; Error 7: relative addressing on non-jump instruction
mov &SOME_LABEL, r1
