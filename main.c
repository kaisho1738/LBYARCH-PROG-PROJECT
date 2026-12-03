#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>

#define DEFAULT_BENCH_RUNS 30

// declaring external .asm file
extern void imgCvtGrayFloatToInt(int height, int width, const float *input,
                                 uint8_t *output);

// Runs the same algorithm in C as a source of truth to verify the x86-64
// assembly output
void imgCvtGrayFloatToInt_C(int height, int width, const float *input,
                            uint8_t *output) {
  if (height <= 0 || width <= 0 || !input || !output) {
    return;
  }

  size_t total = (size_t)height * (size_t)width;
  for (size_t i = 0; i < total; i++) {
    float scaled = input[i] * 255.0f;
    if (scaled < 0.0f) {
      scaled = 0.0f;
    }
    if (scaled > 255.0f) {
      scaled = 255.0f;
    }
    output[i] = (uint8_t)lrintf(scaled);
  }
}

// removes trailing user inputs
static void flush_stdin_line(void) {
  int ch;
  while ((ch = getchar()) != '\n' && ch != EOF) {
  }
}

static double qpc_freq_hz(void) {
  LARGE_INTEGER freq;
  QueryPerformanceFrequency(&freq);
  return (double)freq.QuadPart;
}

static void fill_random_pixels(float *buf, size_t count) {
  for (size_t i = 0; i < count; i++) {
    buf[i] = (float)rand() / (float)RAND_MAX;
  }
}

static void print_uint8_matrix(int height, int width, const uint8_t *data) {
  for (int r = 0; r < height; r++) {
    for (int c = 0; c < width; c++) {
      size_t idx = (size_t)r * (size_t)width + (size_t)c;
      printf("%3u", (unsigned int)data[idx]);
      if (c < width - 1) {
        printf(", ");
      }
    }
    printf("\n");
  }
}

static void print_float_matrix(int height, int width, const float *data) {
  for (int r = 0; r < height; r++) {
    for (int c = 0; c < width; c++) {
      size_t idx = (size_t)r * (size_t)width + (size_t)c;
      printf("%6.2f", data[idx]);
      if (c < width - 1) {
        printf(" ");
      }
    }
    printf("\n");
  }
}

static size_t verify_outputs(int height, int width, const uint8_t *ref,
                             const uint8_t *asm_out, int verbose) {
  size_t total = (size_t)height * (size_t)width;
  size_t mismatches = 0;

  for (size_t i = 0; i < total; i++) {
    if (ref[i] != asm_out[i]) {
      if (verbose && mismatches < 5) {
        int r = (int)(i / (size_t)width);
        int c = (int)(i % (size_t)width);
        printf("  Mismatch at [%d][%d]: C=%u, ASM=%u\n", r, c,
               (unsigned int)ref[i], (unsigned int)asm_out[i]);
      }
      mismatches++;
    }
  }

  if (verbose) {
    if (mismatches == 0) {
      printf("Correctness Check: PASS (%zu / %zu pixels matched, 0 mismatches)\n",
             total, total);
    } else {
      printf("Correctness Check: FAIL (%zu mismatches out of %zu pixels)\n",
             mismatches, total);
    }
  }

  return mismatches;
}

typedef struct {
  double avg_ms;
  double min_ms;
  double max_ms;
} BenchStats;

typedef void (*ConvertKernelFn)(int, int, const float *, uint8_t *);

static BenchStats benchmark_kernel(ConvertKernelFn fn, int height, int width,
                                   const float *input, uint8_t *output,
                                   int runs) {
  double freq = qpc_freq_hz();
  double sum_ms = 0.0;
  double min_ms = 1e30;
  double max_ms = 0.0;

  for (int i = 0; i < runs; i++) {
    LARGE_INTEGER start, end;
    QueryPerformanceCounter(&start);
    fn(height, width, input, output);
    QueryPerformanceCounter(&end);

    double elapsed_ms =
        ((double)(end.QuadPart - start.QuadPart) * 1000.0) / freq;
    sum_ms += elapsed_ms;
    if (elapsed_ms < min_ms) {
      min_ms = elapsed_ms;
    }
    if (elapsed_ms > max_ms) {
      max_ms = elapsed_ms;
    }
  }

  BenchStats stats;
  stats.avg_ms = sum_ms / (double)runs;
  stats.min_ms = min_ms;
  stats.max_ms = max_ms;
  return stats;
}

static void run_and_report_case(int height, int width, const float *input,
                                int show_matrices) {
  // allocate memory to store output
  size_t total = (size_t)height * (size_t)width;
  uint8_t *out_c = (uint8_t *)malloc(total * sizeof(uint8_t));
  uint8_t *out_asm = (uint8_t *)malloc(total * sizeof(uint8_t));

  if (!out_c || !out_asm) {
    fprintf(stderr, "Error: Memory allocation failed for %dx%d image.\n",
            height, width);
    free(out_c);
    free(out_asm);
    return;
  }

  imgCvtGrayFloatToInt_C(height, width, input, out_c);
  imgCvtGrayFloatToInt(height, width, input, out_asm);

  if (show_matrices) {
    printf("\nInput Float Image (%dx%d):\n", height, width);
    print_float_matrix(height, width, input);

    printf("\nOutput Integer Image - x86-64 ASM (%dx%d):\n", height, width);
    print_uint8_matrix(height, width, out_asm);

    printf("\nOutput Integer Image - C Reference (%dx%d):\n", height, width);
    print_uint8_matrix(height, width, out_c);
  }

  printf("\n");
  verify_outputs(height, width, out_c, out_asm, 1);

  free(out_c);
  free(out_asm);
}

static void run_spec_sample(void) {
  const int height = 3;
  const int width = 4;
  const float sample[12] = {0.25f, 0.35f, 0.45f, 0.33f, 0.55f, 0.65f,
                            0.75f, 0.33f, 0.85f, 0.95f, 0.15f, 0.33f};

  printf(
      "\n=== Specification Sample (3x4, Round-to-Nearest Ties-to-Even) ===\n");
  run_and_report_case(height, width, sample, 1);
}

static void run_manual_input(void) {
  int height = 0;
  int width = 0;

  printf("\n=== Manual Input Mode ===\n");
  printf("Enter height and width (e.g. 3 4): ");
  if (scanf("%d %d", &height, &width) != 2 || height <= 0 || width <= 0) {
    printf("Invalid dimensions. Height and width must be positive integers.\n");
    flush_stdin_line();
    return;
  }

  size_t total = (size_t)height * (size_t)width;
  float *input = (float *)malloc(total * sizeof(float));
  if (!input) {
    fprintf(stderr, "Error: Failed to allocate input buffer.\n");
    return;
  }

  printf("Enter %zu float pixel values (in [0.0, 1.0]):\n", total);
  for (size_t i = 0; i < total; i++) {
    if (scanf("%f", &input[i]) != 1) {
      printf("Invalid float input at element %zu.\n", i);
      flush_stdin_line();
      free(input);
      return;
    }
  }
  flush_stdin_line();

  run_and_report_case(height, width, input, (height <= 20 && width <= 20));
  free(input);
}

static int run_single_benchmark(int height, int width, int runs) {
  size_t total = (size_t)height * (size_t)width;
  float *input = (float *)malloc(total * sizeof(float));
  uint8_t *out_c = (uint8_t *)malloc(total * sizeof(uint8_t));
  uint8_t *out_asm = (uint8_t *)malloc(total * sizeof(uint8_t));

  if (!input || !out_c || !out_asm) {
    fprintf(stderr, "Error: Memory allocation failed for %dx%d.\n", height,
            width);
    free(input);
    free(out_c);
    free(out_asm);
    return 0;
  }

  fill_random_pixels(input, total);

  /* Warm-up pass (not timed) */
  imgCvtGrayFloatToInt_C(height, width, input, out_c);
  imgCvtGrayFloatToInt(height, width, input, out_asm);

  size_t mismatches = verify_outputs(height, width, out_c, out_asm, 0);

  BenchStats asm_stats =
      benchmark_kernel(imgCvtGrayFloatToInt, height, width, input, out_asm, runs);
  BenchStats c_stats =
      benchmark_kernel(imgCvtGrayFloatToInt_C, height, width, input, out_c, runs);

  double speedup =
      (asm_stats.avg_ms > 0.0) ? (c_stats.avg_ms / asm_stats.avg_ms) : 0.0;
  printf("| %4dx%-4d | %9zu | %10.4f ms (%7.2f us) | %10.4f ms (%7.2f us) | %6.2fx | %s |\n",
         height, width, total,
         asm_stats.avg_ms, asm_stats.avg_ms * 1000.0,
         c_stats.avg_ms, c_stats.avg_ms * 1000.0,
         speedup,
         (mismatches == 0) ? "PASS" : "FAIL");

  if (mismatches > 0) {
    verify_outputs(height, width, out_c, out_asm, 1);
  }

  free(input);
  free(out_c);
  free(out_asm);
  return (mismatches == 0);
}

static void run_benchmark_suite(int runs) {
  const int sizes[3][2] = {{10, 10}, {100, 100}, {1000, 1000}};

  printf("\n=== Benchmark & Correctness Suite (%d Timed Runs per Size) ===\n",
         runs);
  printf("Timer: Windows QueryPerformanceCounter (kernel execution only)\n\n");
  printf("| Size      | Pixels    | x86-64 ASM Avg            | C Reference Avg           | C / ASM | Status |\n");
  printf("|-----------|-----------|---------------------------|---------------------------|---------|--------|\n");

  int all_pass = 1;
  for (int i = 0; i < 3; i++) {
    if (!run_single_benchmark(sizes[i][0], sizes[i][1], runs)) {
      all_pass = 0;
    }
  }

  printf("\nOverall Correctness Summary: %s (all %d benchmark configurations verified pixel-by-pixel)\n",
         all_pass ? "ALL PASSED (0 mismatches)" : "FAILED", 3);
}

static void run_custom_benchmark(void) {
  int height = 0;
  int width = 0;
  int runs = DEFAULT_BENCH_RUNS;

  printf("\n=== Custom Benchmark ===\n");
  printf("Enter height and width (e.g. 500 500): ");
  if (scanf("%d %d", &height, &width) != 2 || height <= 0 || width <= 0) {
    printf("Invalid dimensions.\n");
    flush_stdin_line();
    return;
  }

  printf("Enter number of timed runs (recommended >= 30): ");
  if (scanf("%d", &runs) != 1 || runs <= 0) {
    printf("Invalid run count.\n");
    flush_stdin_line();
    return;
  }
  flush_stdin_line();

  printf("\n| Size      | Pixels    | x86-64 ASM Avg            | C Reference Avg           | C / ASM | Status |\n");
  printf("|-----------|-----------|---------------------------|---------------------------|---------|--------|\n");
  run_single_benchmark(height, width, runs);
}

static void print_menu(void) {
  printf("\n============================================================\n");
  printf("  Grayscale Float-to-Uint8 Converter (C + x86-64 Scalar SIMD)\n");
  printf("============================================================\n");
  printf("  [1] Manual Input Mode\n");
  printf("  [2] Run Specification Sample (3x4)\n");
  printf("  [3] Run Benchmark & Correctness Suite (10x10, 100x100, 1000x1000 | 30 runs)\n");
  printf("  [4] Custom Size Benchmark\n");
  printf("  [0] Exit\n");
  printf("------------------------------------------------------------\n");
  printf("Select an option: ");
}

int main(int argc, char **argv) {
  srand((unsigned int)time(NULL));

  if (argc > 1) {
    if (strcmp(argv[1], "--sample") == 0) {
      run_spec_sample();
      return 0;
    }
    if (strcmp(argv[1], "--bench") == 0) {
      run_benchmark_suite(DEFAULT_BENCH_RUNS);
      return 0;
    }
  }

  int choice = -1;
  while (1) {
    print_menu();
    if (scanf("%d", &choice) != 1) {
      printf("Invalid input. Please enter a number from 0 to 4.\n");
      flush_stdin_line();
      continue;
    }
    flush_stdin_line();

    switch (choice) {
    case 1:
      run_manual_input();
      break;
    case 2:
      run_spec_sample();
      break;
    case 3:
      run_benchmark_suite(DEFAULT_BENCH_RUNS);
      break;
    case 4:
      run_custom_benchmark();
      break;
    case 0:
      printf("Exiting.\n");
      return 0;
    default:
      printf("Unknown option '%d'. Please select 0-4.\n", choice);
      break;
    }
  }
}
