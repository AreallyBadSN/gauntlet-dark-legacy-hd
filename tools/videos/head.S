    .section .head,"ax"
    .globl _start
_start:
    b hd_play
    .long 0x48445031            /* HDP1 */
    .space 24
    .globl hdr
hdr:
    .space 64
