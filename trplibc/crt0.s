# crt0.s — entry trampoline for trpc-built TRP programs.
#this is a work in progress.
 
.section .text._start
.global _start
.extern main

_start:
    xor %rbp, %rbp        
    and $-16, %rsp         
    call main               

    # rax now holds main()'s return value (SysV: 32-bit int in eax).
    movslq %eax, %rdi       
    mov $0, %rax            
    syscall

    
.Lhang:
    hlt
    jmp .Lhang
