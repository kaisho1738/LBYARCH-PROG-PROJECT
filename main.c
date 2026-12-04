// enables access to the monotonic timer on macos
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// for cross-platform
#ifdef _WIN32
#include <windows.h>
#endif

// sets the number of timed runs for each benchmark
#define BENCH_RUNS 30

// declares the conversion function implemented in assembly
extern void imgCvtGrayFloatToInt(int height, int width, const float *input, uint8_t *output);

// converts float pixels to integers in c to verify the assembly output
static void imgCvtGrayFloatToInt_C(int height, int width, const float *input, uint8_t *output) {
    for (size_t i = 0; i < (size_t)height * width; i++)
        output[i] = (uint8_t)lrintf(input[i] * 255.0f);
}

// retrieves the current high-resolution timer ticks on windows and macos
static uint64_t get_benchmark_ticks(void) {
#ifdef _WIN32
    LARGE_INTEGER ticks;
    QueryPerformanceCounter(&ticks);
    return (uint64_t)ticks.QuadPart;
#else
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }

    return (uint64_t)now.tv_sec * 1000000000ULL + now.tv_nsec;
#endif
}

// returns the number of timer ticks per second
static double get_benchmark_timer_frequency(void) {
#ifdef _WIN32
    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);
    return (double)freq.QuadPart;
#else
    return 1000000000.0;
#endif
}

// removes remaining characters from the input buffer
static void clear_input(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}
}

// reads and validates the image height and width
static int read_image_dimensions(int *height, int *width) {
    printf("Enter height and width with spaces (ex: 2 3): ");

    if (scanf("%d %d", height, width) != 2 ||
        *height <= 0 || *width <= 0 || *height > INT_MAX / *width) {
        printf("Invalid image dimensions.\n");
        clear_input();
        return 0;
    }

    return 1;
}

// counts pixels with different values between two images
static size_t count_pixel_mismatches(const uint8_t *a, const uint8_t *b, size_t count) {
    size_t mismatches = 0;

    for (size_t i = 0; i < count; i++)
        if (a[i] != b[i])
            mismatches++;

    return mismatches;
}

// prints the integer pixels in rows and columns
static void print_matrix(int height, int width, const uint8_t *output) {
    for (int r = 0; r < height; r++) {
        for (int c = 0; c < width; c++)
            printf("%3u%s", (unsigned)output[(size_t)r * width + c], c == width - 1 ? "\n" : ", ");
    }
}

// converts and prints the image using c and assembly, then compares their outputs
static void convert_and_print_image(int height, int width, const float *input, const uint8_t *expected) {
    size_t count = (size_t)height * width;
    uint8_t *out_asm = malloc(count);
    uint8_t *out_c = malloc(count);

    if (!out_asm || !out_c) {
        printf("Memory allocation failed.\n");
        free(out_asm);
        free(out_c);
        return;
    }

    imgCvtGrayFloatToInt(height, width, input, out_asm);
    imgCvtGrayFloatToInt_C(height, width, input, out_c);

    printf("\nInput float image (%dx%d):\n", height, width);

    for (int r = 0; r < height; r++) {
        for (int c = 0; c < width; c++)
            printf("%.2f%s", input[(size_t)r * width + c],
                   c == width - 1 ? "\n" : " ");
    }

    printf("\nAssembly output:\n");
    print_matrix(height, width, out_asm);

    printf("\nC reference output:\n");
    print_matrix(height, width, out_c);

    size_t mismatches = count_pixel_mismatches(out_asm, out_c, count);
    printf("\nCorrectness: %s (%zu/%zu pixels matched)\n",
           mismatches == 0 ? "PASS" : "FAIL", count - mismatches, count);

    if (expected) {
        size_t errors = count_pixel_mismatches(out_asm, expected, count);
        printf("Nearest-rounding sample: %s\n", errors == 0 ? "PASS" : "FAIL");
    }

    free(out_asm);
    free(out_c);
}

// converts the sample image provided in the project instructions using nearest rounding
static void run_sample(void) {
    const float input[] = {
        0.25f, 0.35f, 0.45f, 0.33f,
        0.55f, 0.65f, 0.75f, 0.33f,
        0.85f, 0.95f, 0.15f, 0.33f
    };

    const uint8_t expected[] = {
        64, 89, 115, 84,
        140, 166, 191, 84,
        217, 242, 38, 84
    };

    convert_and_print_image(3, 4, input, expected);
}

// allows the user to enter image dimensions and pixel values
static void run_manual_input(void) {
    int height, width;

    if (!read_image_dimensions(&height, &width))
        return;

    size_t count = (size_t)height * width;
    float *input = malloc(count * sizeof(*input));

    if (!input) {
        printf("Memory allocation failed.\n");
        return;
    }

    printf("Enter %zu pixel values with spaces (range: 0.0 to 1.0) (ex: 0.1 0.5 0.8):\n", count);

    for (size_t i = 0; i < count; i++) {
        if (scanf("%f", &input[i]) != 1 ||
            !(input[i] >= 0.0f && input[i] <= 1.0f)) {
            printf("Invalid pixel at position %zu.\n", i + 1);
            clear_input();
            free(input);
            return;
        }
    }

    clear_input();
    convert_and_print_image(height, width, input, NULL);
    free(input);
}

// measures the average assembly execution time for a given image size
static void run_benchmark(int height, int width, int runs) {
    if (height <= 0 || width <= 0)
        return;

    size_t count = (size_t)height * width;
    float *input = malloc(count * sizeof(*input));
    uint8_t *out_asm = malloc(count);
    uint8_t *out_c = malloc(count);

    if (!input || !out_asm || !out_c) {
        printf("Memory allocation failed.\n");
        free(input);
        free(out_asm);
        free(out_c);
        return;
    }

    for (size_t i = 0; i < count; i++)
        input[i] = (float)rand() / (float)RAND_MAX;

    // runs an initial conversion and generates the expected output before timing
    imgCvtGrayFloatToInt(height, width, input, out_asm);
    imgCvtGrayFloatToInt_C(height, width, input, out_c);

    double frequency = get_benchmark_timer_frequency();
    uint64_t total_ticks = 0;
    size_t mismatches = 0;

    for (int i = 0; i < runs; i++) {
        uint64_t start = get_benchmark_ticks();
        imgCvtGrayFloatToInt(height, width, input, out_asm);
        uint64_t end = get_benchmark_ticks();
        total_ticks += end - start;

        // checks for incorrect pixels without including verification in the execution time
        mismatches += count_pixel_mismatches(out_asm, out_c, count);
    }

    double average_ms = (double)total_ticks * 1000.0 / frequency / runs;
    printf("%4dx%-4d | %9zu | %4d | %11.6f ms | %s (%zu mismatches)\n",
           height, width, count, runs, average_ms,
           mismatches == 0 ? "PASS" : "FAIL", mismatches);

    free(input);
    free(out_asm);
    free(out_c);
}

// runs benchmarks for all required image sizes
static void run_all_benchmarks(void) {
    printf("\nImage size | Pixels    | Runs | Average ASM time | Correctness\n");
    run_benchmark(10, 10, BENCH_RUNS);
    run_benchmark(100, 100, BENCH_RUNS);
    run_benchmark(1000, 1000, BENCH_RUNS);
}

int main(void) {
    int choice;
    while (1) {
        printf("\nGrayscale Float-to-Integer Converter\n"
               "[1] Enter Image Manually\n"
               "[2] Convert Sample Image (3x4)\n"
               "[3] Run Default Benchmarks (30 runs each)\n"
               "[4] Run Custom Image Benchmark (30 runs)\n"
               "[0] Exit\n"
               "Select an option: ");

        int result = scanf("%d", &choice);
        if (result == EOF)
            break;

        clear_input();

        if (result != 1) {
            printf("Invalid option.\n");
            continue;
        }

        switch (choice) {
        case 1:
            run_manual_input();
            break;
        case 2:
            run_sample();
            break;
        case 3:
            run_all_benchmarks();
            break;
        case 4: {
            int height, width;
            if (read_image_dimensions(&height, &width)) {
                clear_input();
                run_benchmark(height, width, BENCH_RUNS);
            }
            break;
        }
        case 0:
            return 0;
        default:
            printf("Invalid option.\n");
        }
    }

    return 0;
}
