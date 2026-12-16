#ifndef PERFORMANCE_H
#define PERFORMANCE_H

#include <vector>

struct PerfResult
{
    int    size;    // message length
    double meanUs;  // mean time for one encode, in microseconds
};

// Runs the benchmark silently (sizes 100, 500, 1000) and returns the results.
std::vector<PerfResult> runBenchmark();

// Benchmarks message encoding and prints the results to the console.
void performanceAnalysis();

#endif // PERFORMANCE_H
