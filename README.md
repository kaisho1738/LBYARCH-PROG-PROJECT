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
- **C Responsibilities ([`main.c`](main.c))**: Console UI, dynamic heap memory allocation, random pixel generation, C reference implementation (`imgCvtGrayFloatToInt_C`), pixel-by-pixel correctness verification, and high-resolution execution timing (`QueryPerformanceCounter`).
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
   Optional CLI shortcuts:
   - `.\grayscale_converter.exe --sample` — runs the 3×4 specification sample directly
   - `.\grayscale_converter.exe --bench` — runs the 30-iteration benchmark & correctness suite directly

---

## Execution Time & Performance Analysis

All benchmarks were measured using Windows `QueryPerformanceCounter` isolating **only** the conversion kernel (`imgCvtGrayFloatToInt` and `imgCvtGrayFloatToInt_C`), averaged across **30 timed runs** per image size with random float pixel values in `[0.0, 1.0]`.

### Measured Results (GCC `-O2`)

| Image Size (`width × height`) | Total Pixels | x86-64 ASM Avg Time | C Reference Avg Time | Speedup (`C / ASM`) | Correctness |
| :---: | :---: | :---: | :---: | :---: | :---: |
| `10 × 10` | `100` | `0.0001 ms` (`0.06 µs`) | `0.0003 ms` (`0.29 µs`) | `4.53x` | PASS (`0` mismatches) |
| `100 × 100` | `10,000` | `0.0045 ms` (`4.54 µs`) | `0.0270 ms` (`27.02 µs`) | `5.96x` | PASS (`0` mismatches) |
| `1000 × 1000` | `1,000,000` | `0.4723 ms` (`472.33 µs`) | `2.9454 ms` (`2,945.37 µs`) | `6.24x` | PASS (`0` mismatches) |

### Measured Results (GCC `-O0`, Unoptimized C Baseline)

| Image Size (`width × height`) | Total Pixels | x86-64 ASM Avg Time | C Reference Avg Time | Speedup (`C / ASM`) | Correctness |
| :---: | :---: | :---: | :---: | :---: | :---: |
| `10 × 10` | `100` | `0.0001 ms` (`0.05 µs`) | `0.0004 ms` (`0.35 µs`) | `6.62x` | PASS (`0` mismatches) |
| `100 × 100` | `10,000` | `0.0045 ms` (`4.53 µs`) | `0.0359 ms` (`35.90 µs`) | `7.92x` | PASS (`0` mismatches) |
| `1000 × 1000` | `1,000,000` | `0.5495 ms` (`549.48 µs`) | `3.6920 ms` (`3,692.02 µs`) | `6.72x` | PASS (`0` mismatches) |

### Short Performance Analysis
1. **Linear Scaling with Pixel Count**: Going from `100` → `10,000` → `1,000,000` pixels (`100×` steps), execution time scales roughly linearly (`~0.06 µs` → `4.54 µs` → `472.33 µs` for x86-64 ASM), matching expected $O(W \times H)$ throughput.
2. **Why x86-64 Scalar SIMD Outperforms C (`~4.5×` to `6.2×` at `-O2`)**:
   - In C, `lrintf()` calls a standard math library routine per pixel (incurring function call/return and rounding/domain-check overhead).
   - In `imgCvtGrayFloatToInt.asm`, each pixel is converted directly in-register (`movss`, `mulss`, `maxss`, `minss`, `cvtss2si`) inside a tight loop with zero call overhead and zero stack accesses.
3. **Cache & Memory Bandwidth Effects**:
   - `10 × 10` (`400 B` input + `100 B` output) and `100 × 100` (`40 KB` + `10 KB`) fit inside L1/L2 CPU caches for low per-pixel latency.
   - `1000 × 1000` (`4 MB` input + `1 MB` output) exceeds L1/L2 cache capacity and becomes constrained by L3/DRAM streaming bandwidth.

---

## Program Output & Correctness Check Screenshot

> *Insert screenshot of the console output showing the correctness check (`--sample` and `--bench` / Menu Options `[2]` and `[3]`) here:*
>
> `![Program Output and Correctness Check](screenshot.png)`

---

## Demo Video (5–10 Minutes)

> *Insert link to your 5–10 minute video demonstrating source code, compilation, and execution of the C and x86-64 program:*
>
> **Video Link:** [Add Video Link Here](#)
