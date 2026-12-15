# PPPE Final Practice: Answers (140 points)

## 1. The upload service (22 points)

Activity 5.

**(a)** (5) The producer reads files far faster (several GB/s) than the
consumer signs them (0.4 GB/s). Nothing makes the producer wait, so files
that have been read but not yet signed pile up in memory: 370 MB is nearly
half of the 773 MB data set. The serial program holds one file at a time.
With ten times the data the backlog grows ten times, to several GB, and
the program runs out of memory.

  * 2 points: the producer is faster than the consumer.
  * 2 points: nothing limits the tasks waiting, so the read files
    accumulate.
  * 1 point: memory grows with the data set (accept "it runs out of
    memory").

**(b)** (4) The producer **waits** (blocks) until a consumer takes a file
out. It reads no further while it waits, so at most 16 files are waiting
in the buffer, plus the ones being read and signed. Memory depends on the
capacity of the buffer and no longer on the size of the data set.

  * 2 points: the producer blocks until there is room.
  * 2 points: so the number of files in memory is bounded by the buffer
    (and the thread count), not the data set.

**(c)** (6)

1. (4 points) The check and the insert are two separate critical sections.
   Both producers can take the lock, see `full == false`, and release it
   before either inserts. Then both insert into a buffer that has one free
   slot. `count` becomes `capacity + 1`, and the second insert wraps around
   to `head` and **overwrites the oldest item, which has not been consumed
   yet**. A file is lost.

     * 2 points: both producers pass the check before either inserts
       (check-then-act).
     * 2 points: the buffer overflows, or an item is overwritten and lost.

2. (2 points) Do the check and the insert in **one** critical section:
   keep the lock from the test of `count` through the update of `count`.
   With a condition variable: `while full: wait`, then insert, all under
   the lock. Also right: check again after taking the lock the second time.

**(d)** (7)

1. (2 points) Every insert takes the same lock, so only one thread is in
   the table at a time. The inserts run one after another, however many
   threads there are.

2. (2 points) Any one of these:
     * the lock's cache line and the table's lines move from core to core
       with every insert, where one thread keeps them in its own cache
     * threads that fail to get the lock sleep and are woken, or spin
     * each hand-over of the lock costs time during which no thread inserts

3. (3 points) The **S = 1** row. A lock limits parallelism by how many
   threads can hold one at a time, and with a single lock that is one, no
   matter how the data underneath is divided. The shards give speedup only
   because each has its own lock.

     * 1 point: the S = 1 row.
     * 2 points: one lock means one insert at a time.

## 2. A triangular loop (25 points)

The loop is made up for this exam; nothing here is measured. The ideas are
Activity 4's.

**(a)** (6) The work up to row `k` goes as `k²`, so the work up to each
quarter point is (1/4)², (2/4)², (3/4)² and 1 of the total: 1/16, 4/16,
9/16, 16/16. Each thread's share is the difference:

| | thread 0 | thread 1 | thread 2 | thread 3 |
|---|---|---|---|---|
| fraction of the work | 1/16 | 3/16 | 5/16 | 7/16 |

  * 2 points: the work up to a quarter point goes as its square.
  * 4 points: the four fractions, 1 each. They must add to 1.

**(b)** (4) The loop ends when thread 3 ends, and thread 3 has 7/16 of the
work.

    speedup ≤ 1 / (7/16) = 16/7 ≈ 2.3

  * 2 points: the slowest thread sets the time.
  * 2 points: 16/7. Carry the fraction from (a) through.

**(c)** (5) Every thread gets rows from the whole range, cheap and
expensive alike. Thread 3's row is only 3 units longer than thread 0's in
each round of four (rows `4m` to `4m + 3`), out of rows that cost up to
1024. Summed over 256 rounds, the four threads' totals differ by less than
1%, so they finish together.

  * 3 points: each thread gets an even mix of cheap and expensive rows.
  * 2 points: neighbouring rows cost nearly the same, so the shares are
    nearly equal.

This works because the cost changes smoothly from row to row. It is still a
static schedule: a loop whose expensive iterations happened to fall on
every fourth row would defeat it.

**(d)** (4) **`schedule(static, 1)`.** It decides who gets each row before
the loop runs, so handing out a row costs nothing. `dynamic, 1` has every
thread take each row from a shared counter while the loop runs. That costs
a fraction of a microsecond per row and the threads contend for the
counter, which is as much as a cheap row's work.

  * 2 points: static, 1.
  * 2 points: dynamic pays to hand out every chunk, and that cost is large
    next to a cheap iteration.

**(e)** (6)

1. (2 points) 1024 / (8 × 4) = **32 rows per grain**, so **32 grains**.

2. (4 points) **Yes.** The trouble in Activity 4 was a grain so heavy that
   the worker holding it could not share it, while the others ran out of
   grains to steal. Here the heaviest grain is 6%, far less than a fair
   share of 25%, and the cost falls off smoothly, so there are always
   grains of a useful size left to steal. Stealing balances the load down
   to the size of a grain, and here that is fine enough.

     * 1 point: yes.
     * 3 points: no single grain is a large part of a worker's share, so
       stealing can still even things out.

   (The last grain: 1 − (31/32)² = 63/1024, about 6%.)

## 3. Which program is which? (23 points)

The four programs are Lecture 18's, in `examples/scaling/` on main: `flat`,
`rising`, `falling` and `cache`, measured on the M5. Program C's speedup at
4 threads is 1.98; the exam rounds it to 2.00.

**(a)** (4)

    1/S = 1/2        1/n = 1/4

    e = (1/2 − 1/4) / (1 − 1/4) = (1/4) / (3/4) = 1/3 ≈ 0.33

3 points for the set-up, 1 for the answer.

**(b)** (8) 2 points each.

| Description | Program | Why |
|---|---|---|
| one unit in ten is serial | **A** | `e` is flat, and near 0.1 |
| 24 bytes per iteration, large arrays | **B** | `e` rises: the memory system fills up |
| a parallel algorithm that does twice the work | **C** | `e` falls: 2 threads are no faster than 1, then it scales |
| the data fits in L1 once it is split | **D** | `e` is negative: more than `n` times faster on `n` threads |

**(c)** (4) `e` is flat at about 0.117, so Amdahl's law describes the
program, and the speedup cannot pass 1/e ≈ **8.5×**.

  * 2 points: a flat `e` is a fixed serial fraction.
  * 2 points: 1/e. Accept anything from 8 to 9, and accept 10 from "one
    unit in ten".

**(d)** (4) **No.** Its `e` is rising, which points to something the
threads share, and its description says what: every iteration moves 24
bytes, so the threads are competing for memory bandwidth. Three threads
already use all of it, and more cores of the same kind bring no more
bandwidth. It needs **more memory bandwidth**, or a program that **moves
fewer bytes** for the same work.

  * 2 points: no; the limit is memory bandwidth, which cores do not add.
  * 2 points: faster memory, or fewer bytes moved.

**(e)** (3) That **the one-thread run is slow for a reason other than
serial code**, so it is an unfair baseline. Here, one thread's data does
not fit in its cache and each of four threads' shares does, so each thread
does its share of the work faster than the single thread did the same
share. The formula assumes the work costs the same however it is divided.

  * 3 points: the parallel run does the same work more cheaply than the
    serial run (here, because of the cache). 2 points for "superlinear
    speedup" with the cache named and no more.

## 4. A year of transactions (22 points)

**(a)** (10) 2 points per loop: 1 for what it needs, 1 for what is shared.

| Loop | What does it need? | What do two iterations both touch? |
|---|---|---|
| A | nothing more | nothing: each writes its own `large[i]` |
| B | a clause: `reduction(+:total)` | `total`, which every iteration reads and writes |
| C | it cannot be done this way | `balance[i-1]`: one iteration writes what the next reads |
| D | a clause: `reduction(min:lowest)` | `lowest`, which every iteration reads and may write |
| E | nothing more | `balance[i]` is read by two iterations and written by none |

Accept "a reduction" without the syntax. For D, accept a lock or an atomic
around the update for 1 point: it is right but slow.

**(b)** (3) In loop C, `balance[i-1]` is **written by the iteration
before**, so iteration `i` must wait for it: the iterations have to run in
order. In loop E, `balance` was finished before the loop started. No
iteration of E writes it, and any number of threads can read the same
value.

  * 3 points: C writes `balance` inside the loop and E only reads it.

**(c)** (3) A reduction combines every iteration into **one** value, and
only the final value is kept. Loop C needs every partial sum: each
`balance[i]` is an output. A thread that starts in the middle of the array
does not know the balance it should start from.

  * 3 points: every intermediate value is needed, not just the last one.

**(d)** (6) This is the prefix sum: version 1 is scan, then add, and version
2 is reduce, then scan.

1. (3 points) **Version 1: 32 bytes** (read and write in pass 1, read and
   write in pass 2). **Version 2: 24 bytes** (read in pass 1, read and
   write in pass 2).

2. (3 points) **Version 2.** When memory bandwidth is the limit, the time
   is the bytes moved divided by the bandwidth. Version 2 moves 24 bytes
   where version 1 moves 32, so it takes about **three quarters of the
   time**.

     * 1 point: version 2.
     * 2 points: time goes as bytes moved, so about 24/32 of the time
       (accept "about 20 to 25% less").

   Measured in class on 8 threads: 24 ms and 20 ms.

## 5. A shared counter (12 points)

`examples/synchronization/results.M5.md`, the contended benchmark.

**(a)** (6) Each increment waits for the **cache line** that holds the
counter. A core must own the line to write it, and only one core can own
it at a time, so the line moves from core to core. With more threads, more
cores are in line for it, so each increment waits through more moves. The
increments still happen one at a time.

  * 3 points: the counter's cache line must move to the core that writes
    it.
  * 3 points: more threads means more cores taking turns with that one
    line.

**(b)** (6) Inside the loop each thread touches only its own variable,
which stays in a register or in that core's cache. Nothing is shared, so
nothing moves between cores and no thread waits for another: the threads
really do run at the same time, and the time per increment falls as cores
are added. The shared counter is touched once per thread, at the end.

It is what `reduction(+:sum)` does.

  * 3 points: no shared data inside the loop, so the threads do not slow
    each other down.
  * 1 point: the shared counter is updated once per thread.
  * 2 points: `reduction`.

## 6. A queue with two indices (14 points)

**(a)** (4) **4 jobs**: from `head` around to just before `tail`, in slots
**6, 7, 0, 1**. As a formula, (tail - head + 8) % 8 = (2 - 6 + 8) % 8 = 4.

  * 2 points: 4 jobs.
  * 2 points: slots 6, 7, 0, 1 in that order. 1 point for the right slots
    in another order.

**(b)** (3) Jobs 1 to 8 went into slots 0 to 7, then `tail` wrapped and
jobs 9 and 10 went into slots 0 and 1. So **10 puts** have finished. The
oldest job is in slot 6, which still holds **job 7**. (6 takes have
finished, and 10 - 6 = 4 jobs wait, as in part (a).)

  * 2 points: job 7. 1 point: 10 puts.

**(c)** (3) **7 jobs.** If `put` filled the eighth slot, `tail` would
advance onto `head`, and `head == tail` already means *empty*. With two
indices and no count, a full queue and an empty queue would look the same,
so one slot is always left unused.

  * 1 point: 7.
  * 2 points: full and empty would both be `head == tail`.

**(d)** (4) The queue is empty, so each consumer waits in
`wait while head == tail` for a `put` that will never come. Nothing tells a
consumer that the producers are done.

The fix is a **`closed` flag** in the queue, kept under the same lock. The
last producer sets it and wakes the waiting consumers. `take` waits while
the queue is empty *and not closed*, and when it is empty and closed it
returns "no more jobs", so the consumer can exit.

  * 2 points: consumers wait forever on an empty queue because nothing
    says the producers have finished.
  * 2 points: a closed (or done) flag that `take` checks, with waiting
    consumers woken when it is set. Accept a special last job, one for
    each consumer.

## 7. Matrix multiply on the roofline (22 points)

**(a)** (4) AI is FLOPs divided by bytes moved from memory, and the loop
order changes neither.

  * **FLOPs:** both kernels do one multiply and one add for every `i`, `j`
    and `k`: 2n³.
  * **bytes:** in both, the two inner loops touch every element of `B` for
    each row `i`. `B` is 16 MB and does not stay in the cache, so both read
    all of `B` from memory n times: 4n² × n = 4n³ bytes.

AI = 2n³ / 4n³ = 0.5 in both. The order of the inner loops changes the
*order* in which `B` is read, not *how much* of it is read.

  * 2 points: the same arithmetic, so the same FLOPs.
  * 2 points: both read all of `B` again for every row `i`, so the same
    bytes.

**(b)** (4) How the inner loop uses the processor, not how much data it
moves. Two reasons from class, 2 points each:

  * **the inner loop reads memory in order.** In `i, j, k` the inner loop
    walks down a column of `B`: each step jumps a whole row ahead and uses
    one float from the cache line it touches. In `i, k, j` it walks along a
    row of `B` and of `C`, uses every float in each line, and the
    prefetcher can follow it.
  * **the inner loop vectorizes.** In `i, k, j` each step updates a
    different `C[i][j]`, so the steps are independent and the compiler does
    several at once with SIMD. In `i, j, k` the inner loop is one long sum
    into one value, each add waiting for the one before.

A reason that is only named ("better locality", "vectorization") with no
explanation is 1 point.

**(c)** (5) Tiling moves fewer bytes for the same FLOPs. Kernel 2 uses a row
of `B` once for each row of `C`, and by the time it comes back to that row
all 16 MB of `B` has gone by, so the row is read from memory again: n
times in all. Kernel 3 works on 64 rows of `B` at a time. That is 64 ×
2048 × 4 bytes = 0.5 MB, which stays in the cache while every row of `C`
uses it. Each row of `B` now comes from memory **once** instead of n times.
The 2n³ FLOPs are unchanged and the bytes are far fewer, so the AI goes up.

  * 2 points: the data that is reused (a block of `B`) is small enough to
    stay in the cache until every use of it is done.
  * 2 points: so `B` is read from memory once and not n times: fewer bytes.
  * 1 point: the FLOPs are the same, so FLOPs per byte rises.

Not required: what is left is `C`, which is read and written once per
block of 64, n/64 times. That is 8n³/64 bytes, and it is why the AI is 16
and not n/6.

**(d)** (5) AI counts bytes moved between **memory and the cache**. In
kernel 3, the load and the store of `C[i][j]` at every step go to the
cache: that row of `C` is already there. Kernel 5 removes those loads and
stores by keeping the sums in registers, which saves trips between the
**core and the cache**, and those were never in the byte count. Kernel 5
reads the same blocks of `B` and passes over `C` the same number of times
as kernel 3, so it moves the same bytes from memory and does the same
FLOPs.

It is faster because the core does less work for each FLOP: no load and
store of `C` for every multiply-add, and 16 registers being added into at
once keep the arithmetic units busy.

  * 3 points: the loads and stores that registers remove were to the
    cache, not to memory, so the bytes moved from memory are the same.
  * 2 points: the same FLOPs and the same bytes give the same AI; the gain
    is in how fast the core does the arithmetic.

**(e)** (4) **Kernel 4.** Both kernels do the same work, so the one with more
GFLOP/s finishes sooner: 65 against 36. The share of the roofline compares
a kernel with the limit at its own AI. Kernel 2's roof is low (56 GFLOP/s)
because its AI is low: it reads all of `B` again for every row. Being
nearer to a low roof is not better than being farther from a high one.

  * 2 points: kernel 4; the same work at more GFLOP/s takes less time.
  * 2 points: the share is measured against each kernel's own AI, and
    kernel 2's roof is lower because it moves more bytes.

The filled circles come from a count of bytes, not from a measurement. The
count for each kernel is in the header of `roofline_figures.py`: data is
free when it is used again while still in the 16 MB cache, and counted
again when a whole matrix has gone by since its last use.

| Kernel | GFLOP/s | Bytes moved | Actual AI |
|---|---:|---|---:|
| 1 `i, j, k` | 1.72 | B read n times: 4n³ | 0.5 |
| 2 `i, k, j` | 35.9 | B read n times: 4n³ | 0.5 |
| 3 `i, k, j`, k in blocks of 64 | 35.3 | C read and written n/64 times: n³/8 | 16 |
| 4 register tiled 4×16 | 65.2 | B read n/4 times: n³ | 2 |
| 5 register tiled, k in blocks of 64 | 101.4 | C read and written n/64 times: n³/8 | 16 |

Kernel 1 is the `i, j, k` loop with `-O3 -ffast-math` and a local
accumulator. Kernel 4 has a higher AI than kernel 2 for the same reason as
in (c): it does 4 rows of `C` for each pass over `B`.
