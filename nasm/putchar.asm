; putchar
; Sends a single character (from rdi) to standard output (fd = 1)
; Argument: rdi = character to print
; Return: none

putchar:
    push    rbp
    mov     rbp, rsp

    ; Allocate 8 bytes and store the character
    sub     rsp, 8
    mov     byte [rsp], dil      ; store only the lowest byte of rdi

    ; Prepare system call for write(1, rsp, 1)
    mov     eax, 1               ; syscall number for write
    mov     edi, 1               ; file descriptor: stdout
    lea     rsi, [rsp]           ; buffer containing character
    mov     edx, 1               ; number of bytes to write
    syscall

    ; Clean up the stack
    add     rsp, 8
    pop     rbp
    ret
