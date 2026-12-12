# Activity 6 answers

## 1a. Machine

MacBook Pro, Apple M4, 16 GB of memory.

The chip has **10 cores**, and they are **not all the same kind**. `sysctl` reports two performance levels and no simultaneous multithreading (`hw.physicalcpu` and `hw.logicalcpu` are both 10):

| level | kind | cores | L1 instruction | L1 data | L2 (shared) |
|---|---|---:|---:|---:|---:|
| `hw.perflevel0` | Performance | 4 | 192 KB | 128 KB | 16 MB |
| `hw.perflevel1` | Efficiency | 6 | 128 KB | 64 KB | 4 MB |

The four performance cores share one 16 MB L2. The six efficiency cores share a separate 4 MB L2 and have smaller L1 caches.

## 1b. Blur

Three runs, no `MAX_THREADS` limit (threads 1–10). The table below is run 2, the one plotted in `blur.mine.svg`. Runs 2 and 3 agree: `e` rises from about 0.06 at 2 threads to about 0.27 at 10, with a step up between 4 and 5 threads. Run 1 is noisier (the 3-thread sample ranges from 0.016 s to 0.038 s) and its `e` at 10 threads is 0.310 rather than 0.276, but the same rise and the same step are there.

| threads | seconds | min_seconds | max_seconds | speedup | e |
|---:|---:|---:|---:|---:|---:|
| 1 | 0.039732 | 0.039010 | 0.040586 | 1.000 | |
| 2 | 0.021059 | 0.020470 | 0.023690 | 1.887 | 0.0601 |
| 3 | 0.015741 | 0.015634 | 0.017034 | 2.524 | 0.0943 |
| 4 | 0.013792 | 0.013464 | 0.014636 | 2.881 | 0.1295 |
| 5 | 0.014702 | 0.014413 | 0.015338 | 2.703 | 0.2125 |
| 6 | 0.014002 | 0.013758 | 0.014816 | 2.838 | 0.2229 |
| 7 | 0.013795 | 0.013552 | 0.014354 | 2.880 | 0.2384 |
| 8 | 0.013809 | 0.013427 | 0.014571 | 2.877 | 0.2544 |
| 9 | 0.013930 | 0.013684 | 0.015510 | 2.852 | 0.2694 |
| 10 | 0.013846 | 0.013431 | 0.014222 | 2.870 | 0.2761 |

## 1c. Trend in `e`

`e` is rising. On run 2 it goes 0.060, 0.094, 0.130 across 2–4 threads, then 0.213, 0.223, 0.238, 0.254, 0.269, 0.276 across 5–10. It never flattens or turns down. The same rise is in runs 1 and 3.

## 1d. What the trend is measuring

The rise means there's a cost that grows with the number of cores. It is not a serial fraction: every pixel is independent, and `schedule(static)` only splits the rows into equal bands.

The image is 128 MB in and 128 MB out, far larger than the 16 MB performance-core L2, so each pass streams through DRAM. Extra threads compete for that bandwidth and add less and less speedup (1.89×, 2.52×, 2.88× on 2–4 threads). Karp–Flatt reads that shortfall as a larger `e`.

## 1e. Jump in `e`

There is a jump between 4 and 5 threads. `e` steps from 0.130 to 0.213, and speedup falls from 2.88× to 2.70×. That is the boundary from 1a: four performance cores, then efficiency cores. The fifth thread gets an equal band of rows on a slower core, and the static split waits for that band. From 6 to 10 threads the speedup stays near 2.8–2.9× while `e` keeps climbing, so the extra efficiency cores do not add throughput. Runs 1 and 3 show the same step at the same place.

## 2a. Hash table

Three runs, no `MAX_THREADS` limit (threads 1–10). The table below is run 1, the one plotted in `hashtable.mine.svg`. All three runs have the same shape: `e` starts near 0.8–0.9 at 2 threads, falls through 4 threads, jumps at 5, then falls again toward about 0.21 at 10 threads. The 2-thread value moves a little between runs (0.878, 0.855, 0.815) because the one-thread median varies; that spread does not change the reading.

| threads | seconds | min_seconds | max_seconds | speedup | e |
|---:|---:|---:|---:|---:|---:|
| 1 | 0.070303 | 0.069303 | 0.073699 | 1.000 | |
| 2 | 0.066005 | 0.064816 | 0.067179 | 1.065 | 0.8777 |
| 3 | 0.040128 | 0.039421 | 0.040290 | 1.752 | 0.3562 |
| 4 | 0.028813 | 0.028222 | 0.035957 | 2.440 | 0.2131 |
| 5 | 0.030772 | 0.029414 | 0.033989 | 2.285 | 0.2971 |
| 6 | 0.028483 | 0.027882 | 0.029026 | 2.468 | 0.2862 |
| 7 | 0.024970 | 0.023935 | 0.025267 | 2.815 | 0.2477 |
| 8 | 0.022071 | 0.021541 | 0.022618 | 3.185 | 0.2159 |
| 9 | 0.022597 | 0.020819 | 0.022908 | 3.111 | 0.2366 |
| 10 | 0.020740 | 0.020614 | 0.020950 | 3.390 | 0.2167 |

## 2b. Trend in `e`

`e` is falling. On the plotted run it drops from 0.878 at 2 threads to 0.213 at 4, jumps to 0.297 at 5, then declines to 0.217 at 10. There is a small bump at 9 threads (0.237). Runs 2 and 3 follow the same fall, the same jump, and the same bump.

## 2c. What the trend is measuring

A falling `e` is a cost paid once and then amortized. The one-thread path never routes: it applies each of the 40 million requests straight into one 4 MB table. For two or more threads every request is written into an outbox and read back after the barrier. That extra traffic is the same size at every thread count, and the threads split it. At 2 threads it almost cancels the parallelism (1.07×, `e` = 0.88). More threads share it, so `e` falls.

On this machine that fall runs across the four performance cores -- a steady drop in `e` from 2 to 4 threads (0.878, 0.356, 0.213). The efficiency cores are slower, but the speedup is still climbing at 10 threads (3.39×), because each added core takes a share of the same routing work.

## 2d. Jump in `e`

There is a jump between 4 and 5 threads, the same place as in Part 1. `e` steps from 0.213 to 0.297, and the speedup dips from 2.44× to 2.29×. That is the boundary from 1a: the fifth thread is the first one on an efficiency core. Each thread gets an equal share of the requests and of the table, and the barrier waits for all of them, so the slower core stretches the run.

Past the jump, `e` falls again, to 0.217 at 10 threads, and the speedup recovers to 3.39×. The efficiency cores still add throughput: each one owns a smaller partition and a share of the routing. All three runs show the jump at 5 threads.
