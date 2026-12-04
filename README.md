# LBYARCH Grayscale Converter

**Group members:** Kim Francis Herrera and Rintaro Iwata

[`main.c`](main.c) reads the image, allocates memory, and prints the results. [`imgCvtGrayFloatToInt.asm`](imgCvtGrayFloatToInt.asm) uses x86-64 scalar SIMD to multiply each pixel by 255 and round it to the nearest integer.

## Build and Run

From the project folder, run `cd scripts`, then use the command for your platform.

| Platform | Requirements | Command |
| --- | --- | --- |
| macOS | Clang, NASM, and Rosetta on Apple Silicon | `bash macos.sh` |
| Windows x64 | NASM and 64-bit MinGW GCC on your PATH | `.\windows.cmd` |

Choose `1` to enter your own image, `2` to run the 3×4 sample, or `3` to run the required benchmarks.

## Correctness

C and assembly matched on all 12 sample pixels. Two values differ from the printed handout. Nearest rounding gives `115` for `0.45 × 255 = 114.75` and `217` for `0.85 × 255 = 216.75`. The handout prints `114` and `216`.

![Terminal output showing the 3×4 sample and all three benchmark correctness checks passing](photos/correctness.png)

## Performance

Measured on Apple Silicon macOS through Rosetta. Each average covers 30 runs of the assembly function. The C comparison happens outside the timed part.

| Image size | Average assembly time | Correctness |
| --- | ---: | --- |
| 10×10 | 0.000267 ms | PASS |
| 100×100 | 0.009600 ms | PASS |
| 1000×1000 | 0.528067 ms | PASS |

The 1000×1000 image has 100 times as many pixels as the 100×100 image and took about 55 times as long in this run. The 10×10 result is near the timer's measurement limit.

## Demo Video

[Watch the grayscale converter demo on YouTube](https://youtu.be/MBPtUepqxKg)
