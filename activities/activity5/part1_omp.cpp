// part1_omp.cpp -- Activity 5, Part 1(a): one producer, many consumers,
// with OpenMP tasks and no buffer between them.
//
//   ./part1_omp <dir> [-v]          threads: OMP_NUM_THREADS
//
// As given, this runs serially: the producer hashes each file itself, one at
// a time. Your job is to make each consume() run in parallel with the
// producer and with the other consumers.

#include "common.hpp"

#include <deque>
#include <omp.h>

// The consumer: hash one file. Each call writes only its own Result, so
// calls for different files share nothing.
static void consume(Item* item, Result* out) {
    *out = hash_item(*item);
    delete item;
}

// The producer: walk dir recursively, read each file, and hand it to a
// consumer. results grows by one slot per file. A deque never moves the slots
// it already holds, so a consumer can fill its slot while the producer keeps
// adding new ones.
static void producer(const std::string& dir, std::deque<Result>& results) {
    for (const auto& entry : fs::recursive_directory_iterator(dir)) {
        if (!entry.is_regular_file()) continue;
        Item* item = new Item(read_file(entry.path()));
        results.emplace_back();
        Result* slot = &results.back();
        // Capture the pointers by value so later iterations cannot overwrite
        // the item/slot this task is supposed to consume. (so different calls share nothing)
        #pragma omp task firstprivate(item, slot)
        consume(item, slot);
    }
    // Join this producer's consume tasks before it returns. The parallel
    // region's implicit barrier would also wait, but taskwait makes the join
    // local: report() must not run until every Result slot is filled.
    #pragma omp taskwait
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <dir> [-v]\n", argv[0]);
        return 1;
    }
    bool verbose = argc > 2 && std::string(argv[2]) == "-v";
    std::deque<Result> results;

    double t0 = now();
    // One thread walks the tree and creates tasks; the rest of the team
    // runs those tasks (and the producer thread can too, at taskwait).
    #pragma omp parallel
    #pragma omp single
    producer(argv[1], results);
    double t1 = now();

    report(std::vector<Result>(results.begin(), results.end()), t1 - t0, verbose);
    return 0;
}
