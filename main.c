#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
                             const uint8_t *asm_out) {
  size_t total = (size_t)height * (size_t)width;
  size_t mismatches = 0;

  for (size_t i = 0; i < total; i++) {
    if (ref[i] != asm_out[i]) {
      if (mismatches < 5) {
        int r = (int)(i / (size_t)width);
        int c = (int)(i % (size_t)width);
        printf("  Mismatch at [%d][%d]: C=%u, ASM=%u\n", r, c,
               (unsigned int)ref[i], (unsigned int)asm_out[i]);
      }
      mismatches++;
    }
  }

  if (mismatches == 0) {
    printf("Correctness Check: PASS (%zu / %zu pixels matched, 0 mismatches)\n",
           total, total);
  } else {
    printf("Correctness Check: FAIL (%zu mismatches out of %zu pixels)\n",
           mismatches, total);
  }

  return mismatches;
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
  verify_outputs(height, width, out_c, out_asm);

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

static void print_menu(void) {
  printf("\n============================================================\n");
  printf("  Grayscale Float-to-Uint8 Converter (C + x86-64 Scalar SIMD)\n");
  printf("============================================================\n");
  printf("  [1] Manual Input Mode\n");
  printf("  [2] Run Specification Sample (3x4)\n");
  printf("  [0] Exit\n");
  printf("------------------------------------------------------------\n");
  printf("Select an option: ");
}

int main(int argc, char **argv) {
  if (argc > 1 && strcmp(argv[1], "--sample") == 0) {
    run_spec_sample();
    return 0;
  }

  int choice = -1;
  while (1) {
    print_menu();
    if (scanf("%d", &choice) != 1) {
      printf("Invalid input. Please enter a number from 0 to 2.\n");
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
    case 0:
      printf("Exiting.\n");
      return 0;
    default:
      printf("Unknown option '%d'. Please select 0-2.\n", choice);
      break;
    }
  }
}
