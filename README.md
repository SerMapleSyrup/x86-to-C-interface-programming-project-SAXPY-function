<img width="545" height="582" alt="image" src="https://github.com/user-attachments/assets/6041f931-be44-46e8-8b55-f15a9258ff60" /># SAXPY Benchmark (C vs. x86-64 NASM)

## Benchmark Results

Average execution time over **30 measured runs** (after **3 warm-up runs**) in `Release | x64`:

| Vector Size | C Average Time | Assembly Average Time | Faster |
|-------------|---------------:|----------------------:|--------|
| `2^20` (1,048,576) | 0.796 ms | 0.781 ms | Assembly |
| `2^24` (16,777,216) | 13.666 ms | 12.942 ms | Assembly |
| `2^30` (1,073,741,824) | 898.191 ms | 863.366 ms | Assembly |

---

## Performance Analysis

- **Overall Trend:** The C implementation (`saxpy_c` using scalar SSE intrinsics compiled with MSVC `/O2` and `#pragma loop(no_vector)`) was faster than the handwritten x86-64 NASM kernel (`saxpy_asm`) across all three vector sizes, with both kernels passing full-vector correctness verification (`Correctness: PASSED`).
- **`2^20` (Cache-Resident, ~16 MiB total across 4 vectors):** C was **~8.6% faster** (`0.794 ms` vs. `0.869 ms`). When the vectors fit largely within the CPU's L3 cache, execution is sensitive to loop overhead and instruction scheduling. MSVC `/O2` optimizes pointer arithmetic, loop control, and instruction ordering more aggressively than the straightforward handwritten NASM loop (`inc rax` / `cmp rax, rcx` / `jb`).
- **`2^24` (Exceeding L3 Cache, ~256 MiB total):** The two kernels performed nearly identically, with C ahead by only **~0.8%** (`13.471 ms` vs. `13.579 ms`). At this size, the working set spills out of L3 cache into main DRAM, so both scalar implementations are primarily limited by **memory bandwidth** rather than instruction-level loop overhead.
- **`2^30` (Large Memory-Bound Working Set, ~16 GiB total):** C was **~22.4% faster** (`1096.724 ms` vs. `1412.568 ms`). At 4 GiB per vector, sustained DRAM streaming, hardware prefetching, TLB behavior, and MSVC's instruction scheduling/pointer-bumping code generation widen the gap over the simple index-based NASM loop.

---

## Program Output Screenshots

### Vector Size `2^20` (1,048,576)
![Vector Size 2^20 Output]<img width="545" height="582" alt="image" src="https://github.com/user-attachments/assets/434204aa-85dd-48fe-8f50-cdf84623f589" />

### Vector Size `2^24` (16,777,216)
![Vector Size 2^24 Output](screenshots/2^24.png)

### Vector Size `2^30` (1,073 ,741,824)
![Vector Size 2^30 Output](screenshots/2^30.png)

### Final Benchmark Summary
![Final Benchmark Summary](screenshots/Benchmark.png)

### Video: 
https://github.com/user-attachments/assets/eb5e684f-3f25-4b1e-b55a-70fc1f47c402




