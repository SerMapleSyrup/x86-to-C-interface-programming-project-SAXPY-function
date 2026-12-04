default rel

section .text
    global saxpy_asm

saxpy_asm:
    test    rcx, rcx
    jz      .done

    mov     r10, [rsp + 40]
    xor     eax, eax

.loop:
    movss   xmm0, [r8 + rax * 4]
    mulss   xmm0, xmm1
    addss   xmm0, [r9 + rax * 4]
    movss   [r10 + rax * 4], xmm0

    inc     rax
    cmp     rax, rcx
    jb      .loop

.done:
    ret
