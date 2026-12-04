# SAXPY Benchmark (C vs. x86-64 NASM)

## Benchmark Results

Average execution time over **30 measured runs** (after **3 warm-up runs**) in `Release | x64`:

| Vector Size | C Average Time | Assembly Average Time | Faster |
|-------------|---------------:|----------------------:|--------|
| `2^20` (1,048,576) | 0.796 ms | 0.781 ms | Assembly |
| `2^24` (16,777,216) | 13.666 ms | 12.942 ms | Assembly |
| `2^30` (1,073,741,824) | 898.191 ms | 863.366 ms | Assembly |

---

## Performance Analysis

- *Overall Trend:* The handwritten x86-64 NASM implementation (saxpy_asm) was consistently faster than the C scalar SSE implementation (saxpy_c) across all three vector sizes by *~1.9% to ~5.3%*, while both kernels passed full-vector correctness verification (Correctness: PASSED).
- **2^20 (Cache-Resident, ~16 MiB total across 4 vectors):** Assembly was *~1.9% faster* (0.781 ms vs. 0.796 ms). At this size, the vectors fit largely within the CPU's L3 cache, so execution is sensitive to function-call and loop overhead. saxpy_asm avoids any stack-frame prologue/epilogue, keeps A in XMM1 and all base pointers in registers (R8, R9, R10), and executes a tight 7-instruction loop.
- **2^24 (Exceeding L3 Cache, ~256 MiB total):** Assembly was *~5.3% faster* (12.942 ms vs. 13.666 ms). Once the working set exceeds L3 cache and streams from main DRAM, both kernels become *memory-bandwidth bound*, keeping their performance close while the compact assembly loop retains a modest advantage.
- **2^30 (Large Memory-Bound Working Set, ~16 GiB total):** Assembly was *~3.9% faster* (863.366 ms vs. 898.191 ms). At 4 GiB per vector, execution time is dominated by DRAM bandwidth and hardware prefetching rather than compute instructions, explaining why both scalar implementations scale nearly linearly with vector size and remain within a few percent of each other.

---

## Program Output Screenshots

### Vector Size `2^20` (1,048,576)
<img width="545" height="582" alt="image" src="https://github.com/user-attachments/assets/434204aa-85dd-48fe-8f50-cdf84623f589" />
<img width="511" height="181" alt="Screenshot 2026-12-05 003633" src="https://github.com/user-attachments/assets/01faa237-9cc3-4a0f-92ea-705f0d1f688e" />

### Vector Size `2^24` (16,777,216)
<img width="524" height="579" alt="Screenshot 2026-12-05 003747" src="https://github.com/user-attachments/assets/710353d0-b9d3-4160-afdf-03b01f827132" />
<img width="516" height="184" alt="Screenshot 2026-12-05 003806" src="https://github.com/user-attachments/assets/0cdb25aa-d01e-4a60-ac49-d402efc71cba" />

### Vector Size `2^30` (1,073 ,741,824)
<img width="545" height="565" alt="Screenshot 2026-12-05 003831" src="https://github.com/user-attachments/assets/3e494b71-e848-45bc-a683-511f23d8852b" />
<img width="507" height="184" alt="Screenshot 2026-12-05 003916" src="https://github.com/user-attachments/assets/cb408e49-6c5a-49bf-a26b-3a9ccbddcff1" />

### Final Benchmark Summary
<img width="692" height="160" alt="Screenshot 2026-12-05 003929" src="https://github.com/user-attachments/assets/411c117f-da32-456e-ada7-75460182a3a9" />

### Video: 
https://github.com/user-attachments/assets/eb5e684f-3f25-4b1e-b55a-70fc1f47c402




