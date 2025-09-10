; putint
; Argument: rdi = integer to print
; Uses: rcx (divider), r8 (remainder), r9 (temp result), r10 (digit count)
; Calls putchar for output

putint:
    push    rbp
    mov     rbp, rsp

    ; Save callee-saved register
    push    r10

    ; Initialize registers
    mov     rcx, 10          ; divider for decimal
    mov     rax, rdi         ; number to print
    xor     r10, r10         ; digit count
    xor     r9, r9           ; clear temp

    cmp     rax, 0
    je      .print_zero
    jge     .convert_digits

    ; If number is negative
    push    rax
    mov     rdi, '-'         ; print minus sign
    call    putchar
    pop     rax
    neg     rax

.convert_digits:
    ; Store digits in reverse on the stack
.loop:
    cmp     rax, 0
    je      .print_digits
    xor     rdx, rdx         ; clear remainder
    div     rcx              ; divide rax by 10 → rdx = digit
    add     dl, '0'          ; convert digit to ASCII
    push    rdx              ; store character on stack
    inc     r10              ; increment digit counter
    jmp     .loop

.print_zero:
    mov     rdi, '0'
    call    putchar
    jmp     .done

.print_digits:
    cmp     r10, 0
    je      .done
    pop     rdi
    call    putchar
    dec     r10
    jmp     .print_digits

.done:
    pop     r10
    mov     rsp, rbp
    pop     rbp
    
    ret
