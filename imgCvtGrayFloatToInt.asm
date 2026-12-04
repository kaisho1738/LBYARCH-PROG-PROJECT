default rel

; Platform-specific registers
%ifidn __OUTPUT_FORMAT__, win64
    %define KERNEL imgCvtGrayFloatToInt
    %define HEIGHT ecx
    %define WIDTH edx
    %define INPUT r8
    %define OUTPUT r9
    section .rdata
%elifidn __OUTPUT_FORMAT__, macho64
    %define KERNEL _imgCvtGrayFloatToInt
    %define HEIGHT edi
    %define WIDTH esi
    %define INPUT rdx
    %define OUTPUT rcx
    build_version macos, 10, 15
    section __TEXT,__const
%endif

    align 4
    scale_255: dd 255.0

section .text
    global KERNEL

KERNEL:
    ; Calculate total pixels
    mov     r11d, HEIGHT
    imul    r11d, WIDTH

    ; Initialize multiplier and pixel index
    movss   xmm1, [scale_255]
    xor     r10, r10

.loop:
    movss   xmm0, [INPUT + r10*4]
    mulss   xmm0, xmm1
    cvtss2si eax, xmm0
    mov     [OUTPUT + r10], al

    inc     r10
    cmp     r10, r11
    jb      .loop

    ret
