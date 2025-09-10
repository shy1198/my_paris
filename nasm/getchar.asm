getchar:
    ; Function prologue
    push    rbp
    mov     rbp, rsp

    ; Allocate 8 bytes on the stack for input buffer
    sub     rsp, 8

    ; Prepare syscall arguments for read(0, buffer, 1)
    xor     rax, rax        ; syscall number for read (0)
    xor     rdi, rdi        ; file descriptor: STDIN (0)
    lea     rsi, [rsp]      ; buffer address on the stack
    mov     rdx, 1          ; number of bytes to read
    syscall

    ; Move the read byte into return register (zero-extended)
    movzx   eax, byte [rsp]

    ; Clean up the stack space
    add     rsp, 8
    pop     rbp
    
    ret
