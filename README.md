# LBYARCH x86-to-C Interface Programming Project

## Group Members
- **Kim Francis Herrera**
- **Rintaro Iwata**

---

## Project Overview

This project converts a 2D grayscale image represented in **single-precision floating-point** (`float`, range `[0.0, 1.0]`) to **8-bit unsigned integer** (`uint8_t`, range `[0, 255]`) using C and x86-64 assembly (`imgCvtGrayFloatToInt`).

Each pixel is mapped using the ratio-and-proportion equation:

$$\frac{f}{i} = \frac{1}{255} \implies i = f \times 255$$

- **Rounding Mode**: IEEE 754 **round-to-nearest, ties-to-even** (`cvtss2si` in x86-64 assembly and `lrintf()` in C), with clamping to `[0.0, 255.0]`.
- **C Responsibilities ([`main.c`](main.c))**: Console UI, dynamic heap memory allocation, C reference implementation (`imgCvtGrayFloatToInt_C`), and pixel-by-pixel correctness verification.
- **x86-64 Assembly Responsibilities ([`imgCvtGrayFloatToInt.asm`](imgCvtGrayFloatToInt.asm))**: Implements `imgCvtGrayFloatToInt()` using functional **scalar SIMD registers** and **scalar SIMD floating-point instructions** under the Windows x64 ABI.

---

## x86-64 Scalar SIMD & ABI Details

**C Function Signature:**
```c
extern void imgCvtGrayFloatToInt(int height, int width, const float *input, uint8_t *output);
```

- **Windows x64 Register Mapping**:
  - `ecx` → `height`
  - `edx` → `width`
  - `r8`  → `const float *input`
  - `r9`  → `uint8_t *output`
- **Scalar SIMD Registers Used**: `xmm0`, `xmm1` (`255.0f`), `xmm2` (`0.0f`)
- **Scalar SIMD Instructions Used**:
  - `movss` — load scalar single-precision float (`input[i]` and constants)
  - `mulss` — scalar single-precision multiply (`f * 255.0f`)
  - `maxss` / `minss` — scalar single-precision clamping to `[0.0f, 255.0f]`
  - `cvtss2si` — scalar single-precision float to 32-bit integer (round-to-nearest, ties-to-even)

---

## How to Compile and Run

### Prerequisites
- **NASM** (Netwide Assembler, e.g., `nasm.exe` from NASM or SASM)
- **64-bit GCC** (e.g., MSYS2 UCRT64 / MinGW-w64 `gcc.exe`)

### Build Commands (Windows PowerShell / Command Prompt)

1. **Assemble the x86-64 kernel** (produces `imgCvtGrayFloatToInt.obj`):
   ```powershell
   nasm -f win64 imgCvtGrayFloatToInt.asm -o imgCvtGrayFloatToInt.obj
   ```
   *(If `nasm` is not on your `PATH`, use the full path, e.g. `& "C:\Program Files (x86)\SASM\NASM\nasm.exe" -f win64 imgCvtGrayFloatToInt.asm -o imgCvtGrayFloatToInt.obj`.)*

2. **Compile and link with GCC**:
   ```powershell
   gcc -O2 -Wall -Wextra main.c imgCvtGrayFloatToInt.obj -o grayscale_converter.exe -lm
   ```

3. **Run the program**:
   ```powershell
   .\grayscale_converter.exe
   ```
   Optional CLI shortcut:
   - `.\grayscale_converter.exe --sample` — runs the 3×4 specification sample directly

---

## Execution Time & Performance Analysis

---

## Program Output & Correctness Check Screenshot

---

## Demo Video (5–10 Minutes)
