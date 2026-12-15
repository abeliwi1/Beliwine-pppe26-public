# PPPE Final: Practice (140 pts)

This practice exam is longer than the final and somewhat harder. It
covers every idea on the final, in different problems, and several ideas
from the activities that are not on the final.

## 1. The upload service (22 pts)

Activity 5 built a service that receives uploaded files and signs each one.
A **producer** reads a file into memory. A **consumer** computes its
signature. Reading runs at several GB/s. Signing runs at about 0.4 GB/s on
one core. The data set is 836 files, 773 MB in all.

**(a)** (5 pts) In Part 1, one producer reads every file and makes each one
a task. There is no buffer and no limit on the number of tasks waiting.

| | Threads | Time | Peak memory |
|---|---|---:|---:|
| serial | 1 | 1.83 s | 43 MB |
| OpenMP tasks | 2 (1 producer, 1 consumer) | 0.73 s | 370 MB |

Why does the task version need so much more memory than the serial one?
What would happen with a data set ten times as large?

==---== 1.3in

**(b)** (4 pts) Part 2 puts a bounded buffer of 16 files between the
producers and the consumers. Peak memory is 123 MB with 1 consumer and 142
MB with 4. What does a producer do when the buffer is full, and why does
that limit the memory?

==---== 1.1in

**(c)** (6 pts) A student writes `put` like this. `L` is the buffer's lock,
and `yield()` lets other threads run.

```
put(item):
    repeat:
        lock(L)
        full = (count == capacity)
        unlock(L)
        if not full:
            lock(L)
            slots[(head + count) % capacity] = item
            count = count + 1
            unlock(L)
            return
        yield()
```

Every access to `head`, `count` and `slots` is inside the lock, and the
program is still wrong.

1. The buffer has one free slot, and two producers call `put` at the same
   time. What can go wrong?

==---== 1.1in

2. How do you fix it?

==---== 0.8in

**(d)** (7 pts) Part 3 is the index of signatures: a hash table that every
consumer inserts into. The table is split into `S` shards, each with its
own lock, and a signature always goes to the same shard. Millions of
inserts per second:

| S \ threads | 1 | 2 | 4 | 8 |
|---|---:|---:|---:|---:|
| 1 | 5.1 | 2.9 | 2.7 | 2.0 |
| 16 | 4.2 | 6.8 | 10.1 | 11.0 |

1. With S = 1, the table gets no faster with more threads. Why?

==---== 0.8in

2. With S = 1, 8 threads are *slower* than 1 thread. Give one reason.

==---== 0.8in

3. A student keeps the 16 shards but replaces the 16 locks with one lock
   for the whole table. The program is still correct. Will its insert
   rates look like the S = 1 row or the S = 16 row? Why?

==---== 1.0in

## 2. A triangular loop (25 pts)

A program compares every row of a table with all the rows before it. Row
`i` does `i + 1` units of work, so later rows cost more:

```
parallel for i in 0 .. 1023:
    for j in 0 .. i:
        compare(row i, row j)
```

The work in rows `0` through `k - 1` is close to `k² / 2` units. The loop
over `i` runs on 4 threads, on 4 identical cores.

**(a)** (6 pts) `schedule(static)` gives each thread 256 rows in a row.
What fraction of all the work does each thread get? Leave your answers as
fractions.

<div class="fill-in tight">

| | thread 0: rows 0–255 | thread 1: rows 256–511 | thread 2: rows 512–767 | thread 3: rows 768–1023 |
|---|---|---|---|---|
| fraction of the work | | | | |

</div>

**(b)** (4 pts) What is the most speedup `schedule(static)` can reach on this
loop? Show your work.

==---== 0.9in

**(c)** (5 pts) `schedule(static, 1)` deals the rows out one at a time, in
turn: thread 0 gets rows 0, 4, 8, ..., thread 1 gets rows 1, 5, 9, ..., and
so on. Nothing is decided while the loop runs. Why does this come close to
a speedup of 4 on this loop?

==---== 1.2in

**(d)** (4 pts) `schedule(dynamic, 1)` also balances this loop. If `compare`
is very cheap, so that the early rows take well under a microsecond each,
which of `schedule(static, 1)` and `schedule(dynamic, 1)` would you expect
to be faster, and why?

==---== 1.1in

**(e)** (6 pts) `cilk_for` cuts the loop into grains of `n / (8P)`
iterations. A grain is run from start to finish by one worker.

1. How many rows are in one grain, and how many grains are there?

==---== 0.5in

2. The costliest grain is the last one, and it holds about 6% of the work.
   In Activity 4 the costliest grain held 20% of the work, and the default
   grain size did badly. Would you expect the default grain size to do
   well on this loop? Why?

==---== 1.2in

## 3. Which program is which? (23 pts)

The Karp–Flatt serial fraction is computed from a measured speedup `S` on
`n` threads:

```
        1/S - 1/n
e  =  -------------
         1 - 1/n
```

Four programs were measured on the 4 performance cores of an Apple M5.

| Threads | 2 | 3 | 4 |
|---|---:|---:|---:|
| program A: speedup | 1.80 | 2.41 | 2.96 |
| program A: `e` | 0.110 | 0.123 | 0.117 |
| program B: speedup | 1.94 | 2.30 | 2.29 |
| program B: `e` | 0.030 | 0.153 | 0.249 |
| program C: speedup | 1.02 | 1.50 | 2.00 |
| program C: `e` | 0.968 | 0.498 | ? |
| program D: speedup | 2.25 | 3.84 | 6.12 |
| program D: `e` | −0.111 | −0.109 | −0.115 |

**(a)** (4 pts) Compute program C's `e` at 4 threads. Show your work.

==---== 1.0in

**(b)** (8 pts) Each of these describes one of the four programs. Write the
letter of the program next to its description.

<div class="fill-in tight">

| Program | Description |
|---|---|
| | One unit of work in ten has to run serially. The rest runs in a parallel loop. |
| | Every iteration is independent. Each one moves 24 bytes to or from arrays far larger than the cache. |
| | On 2 or more threads the program uses a parallel algorithm that does twice the work of the one-thread version. |
| | One thread's data does not fit in its L1 cache. Split among 4 threads, each thread's share does. |

</div>

**(c)** (4 pts) What is the most speedup program A will ever reach, on any
number of cores of the same kind? Show your work.

==---== 0.9in

**(d)** (4 pts) Program B gains nothing from its fourth thread. Would an
8-core machine of the same kind make it faster? What would?

==---== 1.1in

**(e)** (3 pts) Program D is more than 4 times faster on 4 threads, and its
`e` is negative. No program has a negative amount of serial code. What does
a negative `e` tell you?

==---== 1.1in

## 4. A year of transactions (22 pts)

A bank account has `n` transactions in the order they happened. `amount[i]`
is positive for a deposit and negative for a withdrawal. Five loops run
over them, one after another:

```
loop A:  for i in 0 .. n-1:
             large[i] = (abs(amount[i]) > 10000)

loop B:  for i in 0 .. n-1:
             total = total + amount[i]

loop C:  balance[0] = amount[0]
         for i in 1 .. n-1:
             balance[i] = balance[i-1] + amount[i]

loop D:  for i in 0 .. n-1:
             if amount[i] < lowest:
                 lowest = amount[i]

loop E:  for i in 1 .. n-1:
             change[i] = balance[i] - balance[i-1]
```

**(a)** (10 pts) You want to put `#pragma omp parallel for` on each loop.
For each one, say what it needs: **nothing more**, **a clause** (name it),
or **it cannot be done this way**.

<div class="fill-in">

| Loop | What does it need? | What do two iterations both touch, if anything? |
|---|---|---|
| A | | |
| B | | |
| C | | |
| D | | |
| E | | |

</div>

**(b)** (3 pts) Loops C and E both read `balance[i-1]`. Why is that a problem
in loop C and not in loop E?

==---== 1.1in

**(c)** (3 pts) Loop B is fixed by a reduction. Why does a reduction not fix
loop C?

==---== 1.0in

**(d)** (6 pts) Loop C can be done in parallel with a different algorithm.
Each thread takes one block of the transactions, and there are two ways to
make the two passes. A number is 8 bytes, and the arrays are far larger
than the cache.

| | Pass 1 | Pass 2 |
|---|---|---|
| **version 1** | running balance within each block: read `amount`, write `balance` | add the total of the earlier blocks to each element: read `balance`, write `balance` |
| **version 2** | sum each block: read `amount`, write nothing | running balance within each block, starting from the total of the earlier blocks: read `amount`, write `balance` |

1. How many bytes does each version move from or to memory for one
   transaction?

==---== 0.7in

2. On 8 threads both versions are limited by memory bandwidth. Which one
   finishes first, and about how much sooner?

==---== 1.0in

## 5. A shared counter (12 pts)

Every thread increments one shared counter as fast as it can. In class we
measured the time per increment on an Apple M5, for two ways of making the
count correct:

| Threads | 2 | 4 | 10 |
|---|---:|---:|---:|
| atomic increment of the shared counter | 3.9 ns | 8.2 ns | 30.1 ns |
| local: each thread counts in a variable of its own, and adds it to the shared counter once at the end | 0.6 ns | 0.4 ns | 0.2 ns |

**(a)** (6 pts) No thread ever waits for a lock in the atomic version. Why
does each increment take longer as threads are added?

==---== 1.2in

**(b)** (6 pts) The local version gets *faster* as threads are added. Why
does it scale when the atomic version does not? Which OpenMP clause does
the same thing for a sum in a `parallel for`?

==---== 1.2in

## 6. A queue with two indices (14 pts)

A print server keeps its waiting jobs in a circular array of 8 slots. It
keeps no count. It keeps two indices: `head` is the slot of the oldest job,
and `tail` is the slot the next job will go into. Both start at 0.

```
put(job):                                  take():
    wait while (tail + 1) % 8 == head          wait while head == tail
    slots[tail] = job                          job = slots[head]
    tail = (tail + 1) % 8                      head = (head + 1) % 8
                                               return job
```

The server is stopped with `head = 6` and `tail = 2`.

**(a)** (4 pts) How many jobs are waiting? Which slots are they in, oldest
first?

==---== 0.8in

**(b)** (3 pts) The jobs are numbered 1, 2, 3, ... in the order they are
put, and `tail` has wrapped around once. Which job will the next `take`
return? How many `put` calls have finished?

==---== 0.8in

**(c)** (3 pts) What is the largest number of jobs this queue can hold? Why
does `put` wait instead of filling the last slot?

==---== 1.0in

**(d)** (4 pts) Later every producer has put its last job and exited. The
consumers take what is left, call `take` once more, and the program never
ends. Why? What has to be added to the queue to fix it?

==---== 1.3in

## 7. Matrix multiply on the roofline (22 pts)

`C = A × B` for `n × n` matrices of 32-bit floats (4 bytes each), with
`n = 2048`. Each matrix is 16 MB, and the core's cache holds 16 MB. Every
kernel does the same arithmetic: for every `i`, `j` and `k`, one multiply
and one add.

```
kernel 1                                    kernel 2

for i in 0 .. n-1:                          for i in 0 .. n-1:
    for j in 0 .. n-1:                          for k in 0 .. n-1:
        for k in 0 .. n-1:                          for j in 0 .. n-1:
            C[i][j] += A[i][k] * B[k][j]                C[i][j] += A[i][k] * B[k][j]
```

  * **kernel 3** is kernel 2 with `k` in blocks of 64: it finishes 64 rows
    of `B` for every row of `C` before it moves to the next 64
  * **kernel 4** keeps the partial sums for a 4 × 16 block of `C` in
    registers for the whole `k` loop, and stores them to `C` at the end
  * **kernel 5** is kernel 4 with `k` in blocks of 64

The figure shows the roofline for one core of an Apple M5 (memory
bandwidth 112 GB/s, peak compute 130 GFLOP/s) and the five kernels. Each
kernel appears twice, at the same height:

  * an **open** circle at the arithmetic intensity (AI) we plotted in
    class, n/6, where each matrix moves between memory and the cache once
  * a **filled** circle at the kernel's actual AI: its FLOPs divided by
    the bytes it really moves from memory, counting data again each time it
    has left the cache and is read again

![The single-core roofline and five matrix-multiply kernels, each as an open circle at AI = 341 and a filled circle at its actual AI](mm_roofline.svg)

==page==

**(a)** (4 pts) Kernels 1 and 2 have the same actual AI, 0.5. Why does
changing the loop order from `i, j, k` to `i, k, j` not change the AI?

==---== 1.3in

**(b)** (4 pts) At the same AI, kernel 2 is 20 times faster than kernel 1.
To what do we attribute the improvement?

==---== 1.3in

**(c)** (5 pts) Kernel 3 has an AI of 16, where kernel 2 has 0.5. How does
tiling increase the AI?

==---== 1.4in

**(d)** (5 pts) Kernel 5 is kernel 3 with the partial sums in registers. It
is almost 3 times faster, at the same AI. Why does moving the partial sums
into registers not change the AI?

==---== 1.4in

**(e)** (4 pts) Kernel 2 runs at 36 GFLOP/s, which is 64% of the roofline at
its AI. Kernel 4 runs at 65 GFLOP/s, which is 50% of the roofline at its AI.
Both do the same 2n³ FLOPs. Which one is more efficient? Explain your
answer.

==---== 1.3in
