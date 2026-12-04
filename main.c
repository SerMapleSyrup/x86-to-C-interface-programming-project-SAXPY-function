#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "saxpy.h"

#define WARMUP_RUNS     3
#define BENCHMARK_RUNS  30
#define VERIFY_TOL      1e-5f
#define PREVIEW_COUNT   10

typedef void (*saxpy_kernel_fn)(size_t n, float a, const float *x, const float *y, float *z);

typedef struct {
    const char *label;
    size_t n;
    int tested;
    int passed;
    double c_avg_sec;
    double asm_avg_sec;
    double c_runs_sec[BENCHMARK_RUNS];
    double asm_runs_sec[BENCHMARK_RUNS];
} BenchmarkResult;

static double benchmark_kernel(
    saxpy_kernel_fn kernel,
    size_t n,
    float a,
    const float *x,
    const float *y,
    float *z,
    LARGE_INTEGER freq,
    double run_times_sec[BENCHMARK_RUNS])
{
    int run;
    double total_ticks = 0.0;

    for (run = 0; run < WARMUP_RUNS; run++) {
        kernel(n, a, x, y, z);
    }

    for (run = 0; run < BENCHMARK_RUNS; run++) {
        LARGE_INTEGER start;
        LARGE_INTEGER end;
        double ticks;

        QueryPerformanceCounter(&start);
        kernel(n, a, x, y, z);
        QueryPerformanceCounter(&end);

        ticks = (double)(end.QuadPart - start.QuadPart);
        total_ticks += ticks;

        if (run_times_sec != NULL) {
            run_times_sec[run] = ticks / (double)freq.QuadPart;
        }
    }

    return (total_ticks / (double)BENCHMARK_RUNS) / (double)freq.QuadPart;
}

static void init_vectors(size_t n, float *x, float *y)
{
    for (size_t i = 0; i < n; i++) {
        x[i] = (float)(i % 1000) * 0.5f;
        y[i] = (float)((i * 3) % 1000) * 0.25f + 1.0f;
    }
}

static int verify_results(size_t n, const float *z_c, const float *z_asm)
{
    for (size_t i = 0; i < n; i++) {
        float c_val = z_c[i];
        float asm_val = z_asm[i];
        float diff = fabsf(c_val - asm_val);

        if (isnan(c_val) || isnan(asm_val) || !(diff <= VERIFY_TOL)) {
            printf("Mismatch at index %zu: C = %.6f, Assembly = %.6f, Abs Diff = %.9g\n",
                   i, (double)c_val, (double)asm_val, (double)diff);
            return 0;
        }
    }
    return 1;
}

static void print_run_times(const double run_times_sec[BENCHMARK_RUNS])
{
    printf("Individual Run Times (%d runs, in ms):\n", BENCHMARK_RUNS);
    for (int i = 0; i < BENCHMARK_RUNS; i++) {
        if (i % 5 == 0) {
            printf("  Runs %2d-%2d:", i + 1, (i + 5 <= BENCHMARK_RUNS) ? (i + 5) : BENCHMARK_RUNS);
        }
        printf(" %8.3f", run_times_sec[i] * 1000.0);
        if ((i + 1) % 5 == 0 || i + 1 == BENCHMARK_RUNS) {
            printf("\n");
        }
    }
}

static void print_first_ten(const char *label, size_t n, const float *z)
{
    size_t count = (n < PREVIEW_COUNT) ? n : PREVIEW_COUNT;
    printf("First %zu Elements - %s:\n", count, label);
    for (size_t i = 0; i < count; i++) {
        printf("Z[%zu] = %.6f\n", i, (double)z[i]);
    }
    printf("\n");
}

static int allocate_buffers(
    size_t n,
    float **x_out,
    float **y_out,
    float **zc_out,
    float **zasm_out)
{
    *x_out = NULL;
    *y_out = NULL;
    *zc_out = NULL;
    *zasm_out = NULL;

    if (n == 0 || n > SIZE_MAX / sizeof(float)) {
        fprintf(stderr, "Error: Vector size %zu overflows size_t byte calculation.\n", n);
        return 0;
    }

    size_t bytes = n * sizeof(float);
    float *x = (float *)malloc(bytes);
    float *y = (float *)malloc(bytes);
    float *z_c = (float *)malloc(bytes);
    float *z_asm = (float *)malloc(bytes);

    if (!x || !y || !z_c || !z_asm) {
        double gib_total = (4.0 * (double)bytes) / (1024.0 * 1024.0 * 1024.0);
        fprintf(stderr,
                "Memory allocation failed for Vector Size %zu (requires ~%.2f GiB total for 4 vectors).\n",
                n, gib_total);
        free(x);
        free(y);
        free(z_c);
        free(z_asm);
        return 0;
    }

    *x_out = x;
    *y_out = y;
    *zc_out = z_c;
    *zasm_out = z_asm;
    return 1;
}

static int run_benchmark_case(const char *label, size_t n, float a, LARGE_INTEGER freq, BenchmarkResult *res)
{
    float *x = NULL;
    float *y = NULL;
    float *z_c = NULL;
    float *z_asm = NULL;

    res->label = label;
    res->n = n;
    res->tested = 0;
    res->passed = 0;
    res->c_avg_sec = 0.0;
    res->asm_avg_sec = 0.0;

    printf("========================================\n");
    printf("Vector Size: %zu (%s)\n", n, label);
    printf("========================================\n\n");

    if (!allocate_buffers(n, &x, &y, &z_c, &z_asm)) {
        printf("Status: SKIPPED due to insufficient memory.\n\n");
        return 0;
    }

    init_vectors(n, x, y);

    res->c_avg_sec = benchmark_kernel(saxpy_c, n, a, x, y, z_c, freq, res->c_runs_sec);
    res->asm_avg_sec = benchmark_kernel(saxpy_asm, n, a, x, y, z_asm, freq, res->asm_runs_sec);
    res->passed = verify_results(n, z_c, z_asm);
    res->tested = 1;

    printf("C Kernel:\n");
    print_run_times(res->c_runs_sec);
    printf("Average Execution Time: %.6f s (%.3f ms)\n\n",
           res->c_avg_sec, res->c_avg_sec * 1000.0);

    printf("Assembly Kernel:\n");
    print_run_times(res->asm_runs_sec);
    printf("Average Execution Time: %.6f s (%.3f ms)\n\n",
           res->asm_avg_sec, res->asm_avg_sec * 1000.0);

    printf("Correctness: %s\n\n", res->passed ? "PASSED" : "FAILED");

    print_first_ten("C", n, z_c);
    print_first_ten("Assembly", n, z_asm);

    free(x);
    free(y);
    free(z_c);
    free(z_asm);
    return 1;
}

int main(void)
{
    LARGE_INTEGER freq;
    if (!QueryPerformanceFrequency(&freq) || freq.QuadPart <= 0) {
        fprintf(stderr, "Error: QueryPerformanceFrequency failed.\n");
        return 1;
    }

    const float scalar_a = 2.0f;

    const char *primary_labels[3] = { "2^20", "2^24", "2^30" };
    const size_t primary_sizes[3] = {
        (size_t)1 << 20,
        (size_t)1 << 24,
        (size_t)1 << 30
    };

    BenchmarkResult results[4];
    int result_count = 0;

    printf("========================================\n");
    printf("SAXPY BENCHMARK\n");
    printf("========================================\n");
    printf("Scalar A        : %.2f\n", (double)scalar_a);
    printf("Warm-up Runs    : %d\n", WARMUP_RUNS);
    printf("Measured Runs   : %d\n\n", BENCHMARK_RUNS);

    for (int i = 0; i < 3; i++) {
        int ok = run_benchmark_case(primary_labels[i], primary_sizes[i], scalar_a, freq, &results[result_count]);
        result_count++;

        if (!ok && i == 2) {
            printf("Attempting fallback vector size 2^29...\n\n");
            if (!run_benchmark_case("2^29 (Fallback)", (size_t)1 << 29, scalar_a, freq, &results[result_count])) {
                printf("Attempting fallback vector size 2^28...\n\n");
                run_benchmark_case("2^28 (Fallback)", (size_t)1 << 28, scalar_a, freq, &results[result_count]);
            }
            result_count++;
        }
    }

    printf("========================================\n");
    printf("FINAL BENCHMARK SUMMARY\n");
    printf("========================================\n\n");

    printf("| %-15s | %-18s | %-18s | %-10s |\n",
           "Vector Size", "C Average Time", "Assembly Average Time", "Faster");
    printf("|-----------------|--------------------|-----------------------|------------|\n");

    for (int i = 0; i < result_count; i++) {
        if (!results[i].tested) {
            printf("| %-15s | %-18s | %-21s | %-10s |\n",
                   results[i].label, "Skipped (OOM)", "Skipped (OOM)", "N/A");
        } else {
            char c_buf[32];
            char asm_buf[32];
            const char *faster = "Tie";

            snprintf(c_buf, sizeof(c_buf), "%.3f ms", results[i].c_avg_sec * 1000.0);
            snprintf(asm_buf, sizeof(asm_buf), "%.3f ms", results[i].asm_avg_sec * 1000.0);

            if (results[i].c_avg_sec < results[i].asm_avg_sec) {
                faster = "C";
            } else if (results[i].asm_avg_sec < results[i].c_avg_sec) {
                faster = "Assembly";
            }

            printf("| %-15s | %-18s | %-21s | %-10s |\n",
                   results[i].label, c_buf, asm_buf, faster);
        }
    }
    printf("\n");

    return 0;
}
