# LBYARCH Grayscale Converter

**Group members:** Kim Francis Herrera and Rintaro Iwata

The program converts grayscale pixels from floats (0–1) to bytes (0–255). It multiplies each pixel by 255 and rounds to the nearest integer. With the default rounding mode, exact halfway values round to the even integer.

[`main.c`](main.c) reads input, allocates memory, prints results, and times the conversion. [`imgCvtGrayFloatToInt.asm`](imgCvtGrayFloatToInt.asm) converts one pixel at a time using x86-64 scalar SIMD.

## How to Compile and Run

### Quick start with scripts

From the project folder, run `cd scripts` first. Each script builds the C and assembly program in the project's `build/` folder and opens the menu.

| Platform | Tools needed | Command |
| --- | --- | --- |
| macOS | Clang, NASM, and Rosetta on Apple Silicon | `bash macos.sh` |
| Windows x64 | NASM and 64-bit MinGW GCC on your PATH | `.\windows.cmd` |

On macOS, install Clang with `xcode-select --install` and NASM with `brew install nasm` if you use Homebrew. On Apple Silicon, run `arch -x86_64 /usr/bin/true` to check for Rosetta. If Rosetta is missing, run `softwareupdate --install-rosetta`.

Choose menu option `1` for manual input, `2` for the 3×4 sample, `3` for the benchmark suite, or `4` for a custom benchmark.

## Correctness

C and assembly matched on all 12 sample pixels. The printed handout matches 10 of the 12. Two entries differ from nearest rounding.

| Input | Input × 255 | C and assembly | Printed handout |
| ---: | ---: | ---: | ---: |
| 0.45 | 114.75 | 115 | 114 |
| 0.85 | 216.75 | 217 | 216 |

The sample checks that C and assembly agree and that the assembly output follows nearest rounding. The macOS assembly build passed. The Windows assembly object built successfully. The current Windows executable still needs to be linked and run on Windows.

## Performance

Each value is an average of 30 timed conversions in microseconds. The table shows earlier builds with the compiler flags listed below. The current [macOS script](scripts/macos.sh) and [Windows script](scripts/windows.cmd) use compiler defaults. The current benchmark times the assembly conversion and checks its output against C.

| Image size | macOS C / ASM (Clang `-O2`, Rosetta) | Windows C / ASM (GCC `-O2`) | Windows C / ASM (GCC `-O0`) |
| --- | ---: | ---: | ---: |
| 10×10 | 0.07 / 0.13 | 0.29 / 0.06 | 0.35 / 0.05 |
| 100×100 | 4.50 / 4.90 | 27.02 / 4.54 | 35.90 / 4.53 |
| 1000×1000 | 443.20 / 473.27 | 2945.37 / 472.33 | 3692.02 / 549.48 |

Larger images took longer because each converter visits every pixel once. Assembly was faster in the earlier Windows runs. C was slightly faster at the two larger sizes in the macOS Rosetta run.
