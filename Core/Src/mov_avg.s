/*
 * mov_avg.s
 *
 * Created on: 2/2/2026
 * Author: Hitesh B, Hou Linxin
 */
.syntax unified
 .cpu cortex-m4
 .thumb
 .global mov_avg
 .equ N_MAX, 8
 .bss
 .align 4

 .text
 .align 2
@ CG2028 Assignment, Sem 2, AY 2025/26
@ (c) ECE NUS, 2025
@ Write Student 1’s Name here: ABCD (A1234567R)
@ Write Student 2’s Name here: WXYZ (A0000007X)
@ You could create a look-up table of registers here:
@ R0 ...
@ R1 ...
@ write your program from here:
mov_avg:
 PUSH {r2-r11, lr}
 CMP R0, #0
 BEQ ZERO_CASE

 MOV R2, R0
 MOV R3, #0

 B LOOP

 ZERO_CASE:
 	POP {r2-r4, pc}

 LOOP:
 	LDR R4, [R1], #4
 	ADD R3, R4
 	SUBS R2, #1
 	BNE LOOP
 SDIV R0, R3, R0
 POP {r2-r11, pc}
