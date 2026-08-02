# syscall.s — long trp_syscall(long num, long a1, long a2, long a3,
#                               long a4, long a5, long a6);


.section .text
.global trp_syscall

trp_syscall:
    mov 8(%rsp), %r11    
                          
    mov %rdi, %rax        
    mov %rsi, %rdi         
    mov %rdx, %rsi          
    mov %rcx, %rdx          
    mov %r8,  %r10             
    mov %r9,  %r8               
    mov %r11, %r9               
    syscall
    ret
