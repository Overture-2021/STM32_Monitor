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
@ Write Student 1’s Name here: Wang Pengjin (A0311902U)
@ Write Student 2’s Name here: Cui Jiahao (A0311801X)
@ You could create a look-up table of registers here:
@ R0 Input: Size of filter / Output: Average of values
@ R1 Input: Address of buffer
@ R2 Counter
@ R3 Sum of values
@ R4 Current value
@ write your program from here:
mov_avg:
 PUSH {r2-r4, lr}
 CMP R0, #0
 BLE N_Z_CASE

 MOV R2, R0
 MOV R3, #0

 LOOP:
 	LDR R4, [R1], #4
 	ADD R3, R4
 	SUBS R2, #1
 	BNE LOOP
 SDIV R0, R3, R0
 POP {r2-r4, pc}

 N_Z_CASE:
 	MOV R0, #0
 	POP {r2-r4, pc}


