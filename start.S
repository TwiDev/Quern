    .text
    .globl _start
_start:
    la    sp, stack_top        # give C a stack

    la    t0, __bss_start      # set global variables to zero
    la    t1, _end
1:  bgeu  t0, t1, 2f
    sb    zero, 0(t0)
    addi  t0, t0, 1
    j     1b

2:  call  main
3:  wfi                        # nothing left to do
    j     3b

    .bss
    .balign 16
    .space 4096
stack_top:
