# Activity 5 — Written Responses

Platform: macOS on Apple silicon. Other CPU-heavy programs were closed and
the machine was plugged in while measuring.

## Machine details

| Item | Value |
|---|---|
| Mac model | MacBook Pro, Apple M4, 16 GB |
| Cores | 10 (`hw.ncpu`; 4 performance + 6 efficiency) |
| macOS version | 27.2.1 |
| OpenCilk version | OpenCilk 3.0.0 (clang/LLVM 19.1.7, commit `cd8ccfc1fd8293654dde7bf26657f08f89c7e54b`), `~/opencilk/bin/clang++` |

"All cores" is 10 threads/workers, the OpenMP and Cilk default on this machine.

## Part 1 — one producer, no buffer

### 1(b) Measurements

Fingerprint `437b7949cd28415c5a1792b2b17ba838` on every run, matching `serial`.

| | threads | time | peak memory |
|---|---|---|---|
| `serial` | 1 | 2.050 s | 42 MB |
| `part1_omp` | `OMP_NUM_THREADS=2` | 0.709 s | 370 MB |
| `part1_omp` | all cores (10) | 0.263 s | 240 MB |
| `part1_cilk` | `CILK_NWORKERS=2` | 0.743 s | 51 MB |
| `part1_cilk` | all cores (10) | 0.278 s | 81 MB |

### 1(c) Hazard

There is no bound on outstanding work, so a fast producer can fill memory.
The producer never waits: for every file it allocates an `Item` with the
full bytes, enqueues a `Result` slot, and hands the pointers to a consumer.
Only `consume` frees that `Item`. With no buffer between them, the number of
live files is however far the producer has run ahead, up to the whole
dataset (773 MB) plus the results deque.

That is the two-thread OpenMP case. Receiving is I/O; signing is CPU at
about 0.4 GB/s on one core, so one consumer cannot keep up. Serial holds
one file at a time (42 MB peak). OpenMP with two threads is 0.709 s but
370 MB: the `single` thread keeps reading while tasks sit unrun. Ten
consumers cut that to 240 MB because they drain faster, but the producer
still has no backpressure. Cilk stays near 51–81 MB because the spawning
worker usually runs `consume` itself and thieves steal the continuation, so
the producer does not race as far ahead. That is a scheduler accident, not a
bound: the design still has no place for a full producer to wait.

## Part 2 — many producers, a bounded circular buffer

### 2(a) Measurements

Fingerprint `437b7949cd28415c5a1792b2b17ba838` on every run, matching `serial`.

| | consumers | buffer | time | peak memory |
|---|---|---|---|---|
| `part2_omp` | 1 | 16 | 1.540 s | 120 MB |
| `part2_omp` | 4 | 16 | 0.429 s | 142 MB |
| `part2_omp` | 1 | 1000 | 1.272 s | 757 MB |

### 2(b) Addressing the Part 1 hazard

The circular buffer is a capacity limit, and `put` waits when that limit is
reached. At most `-b` files sit in the buffer; a producer that has already
read the next file blocks in `put` until a consumer calls `take`. That is
the backpressure Part 1 was missing: outstanding bytes no longer grow with
how far the producer has run ahead, only with the buffer size (plus one
in-flight file per blocked producer).

The measurements show the bound doing the work. With one consumer and
`-b 16`, peak memory is 120 MB. The same one consumer with `-b 1000` is
757 MB, essentially the whole dataset, because 1000 slots are enough that
producers almost never wait. Four consumers at `-b 16` stay at 142 MB: they
make the run faster, but the cap is still 16 files in the buffer.

## Part 3 — the deduplication index

### 3(b) Insert rate (millions per second)

From `make bench`. Every run printed `ok`.

| S \ threads | 1 | 2 | 4 | 8 |
|---|---|---|---|---|
| 1 | 4.98 | 3.37 | 3.12 | 2.00 |
| 4 | 3.98 | 5.80 | 6.82 | 5.47 |
| 8 | 4.03 | 6.10 | 8.59 | 8.12 |
| 16 | 3.84 | 6.46 | 9.58 | 10.49 |
| 32 | 3.67 | 6.24 | 9.25 | 9.89 |

### 3(c) S = 1 as threads increase

The insert rate falls: 4.98 → 3.37 → 3.12 → 2.00 million/s from 1 to 8
threads. One shard is one lock and one `unordered_map`. Every insert
serializes on that lock, so extra threads cannot do insert work in parallel.
They only add contention: threads wait, the lock and the table bounce between
caches, and the rate drops below the single-thread baseline.

### 3(d) Why more shards help, then level off

A digest always maps to one shard (`digest[0] % S`), and each shard has its
own lock. Two inserts on different shards do not wait for each other, so
raising S is how the table actually uses more than one thread. From S = 1 to
S = 16 at 8 threads the rate goes 2.00 → 5.47 → 8.12 → 10.49.

It levels off once there are already enough independent locks for the
threads you have. With 8 threads, S = 16 is about two shards per thread;
collisions are uncommon, and S = 32 is a bit slower (9.89), not faster. Extra
shards still cost: more maps, more locks, worse locality. When there are
more threads than shards they start fighting again: S = 4 is 6.82 at 4
threads and only 5.47 at 8.

### 3(e) `#pragma omp critical`

`#pragma omp critical` names a single, program-wide lock. An unnamed
critical is one lock for every critical region; a named one (`critical
(index)`) is still one lock for that name, not one lock per shard object.
You cannot give each shard its own critical at run time. Every `insert`
would take the same lock, so different shards could not run at the same
time. The table would stay correct, but the 4- and 8-thread rates would look
like the S = 1 row no matter how large S was. That is why 3(a) uses an
`omp_lock_t` per shard instead.
