; Brief: getint
; Reads an integer from standard input (supports optional negative sign)
; Arguments: none
; Return: integer in rax

getint:
    push    rbp
    mov     rbp, rsp

    ; Save non-volatile registers
    push    r14
    push    r15
    push    rbx

    call    getchar            ; get first character

    xor     r14, r14           ; r14 = digit counter
    xor     r15, r15           ; r15 = sign flag (0 = pos, 1 = neg)
    xor     rbx, rbx           ; rbx = result accumulator

    cmp     rax, '-'           
    jne     .check_digit       ; not a minus, jump to digit check
    mov     r15, 1             ; mark as negative number
    call    getchar            ; consume next character

.check_digit:
    cmp     rax, 0
    je      .finish            ; end of input (null terminator)
    cmp     rax, '0'
    jb      .finish            ; below '0'
    cmp     rax, '9'
    ja      .finish            ; above '9'

.process_digit:
    ; Convert character to digit and accumulate
    lea     rbx, [rbx + rbx*4] ; rbx = rbx * 5
    shl     rbx, 1             ; rbx *= 2 → total: rbx * 10
    sub     rax, '0'           ; rax = digit value
    add     rbx, rax           ; add to accumulator
    inc     r14                ; digit count++
    call    getchar
    jmp     .check_digit

.finish:
    mov     rax, rbx           ; move result to return register
    test    r15, r15
    jz      .done              ; positive number
    neg     rax                ; apply negation

.done:
    cmp     r14, 0
    je      .error             ; no digits read → error

    pop     rbx
    pop     r15
    pop     r14
    mov     rsp, rbp
    pop     rbp
    ret

.error:
    ; Exit process with error code 5
    mov     rax, 60            ; syscall: exit
    mov     rdi, 5             ; exit code = 5

    
    syscall
