default rel

section .rdata
    align 4
    scale_255: dd 255.0
    zero_f:    dd 0.0

section .text
    global imgCvtGrayFloatToInt

; void imgCvtGrayFloatToInt(int height, int width, const float *input, uint8_t *output)
; Windows x64 ABI:
;   ecx = height
;   edx = width
;   r8  = const float *input
;   r9  = uint8_t *output
imgCvtGrayFloatToInt:
    ; Guard against non-positive dimensions or null pointers
    test    ecx, ecx
    jle     .done
    test    edx, edx
    jle     .done
    test    r8, r8
    jz      .done
    test    r9, r9
    jz      .done

    ; total_pixels = (int64_t)height * (int64_t)width -> r11
    movsxd  r11, ecx
    movsxd  rax, edx
    imul    r11, rax

    ; Load scalar SIMD float constants
    movss   xmm1, [scale_255]       ; xmm1 = 255.0f
    movss   xmm2, [zero_f]          ; xmm2 = 0.0f

    xor     r10, r10                ; pixel index i = 0

.loop:
    movss   xmm0, [r8 + r10*4]      ; scalar load float input[i]
    mulss   xmm0, xmm1              ; scalar float multiply: f * 255.0f
    maxss   xmm0, xmm2              ; clamp lower bound >= 0.0f
    minss   xmm0, xmm1              ; clamp upper bound <= 255.0f
    cvtss2si eax, xmm0              ; scalar float-to-int (round to nearest, ties to even)
    mov     [r9 + r10], al          ; store uint8_t output[i]

    inc     r10
    cmp     r10, r11
    jb      .loop

.done:
    ret
