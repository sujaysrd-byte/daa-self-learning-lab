// Shared helpers for the self-learning lab programs.
#pragma once
#include <chrono>
#include <iostream>
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

// Prints one test case and compares the expected and actual results.
inline void report(const std::string& type, const std::string& input,
                   const std::string& expected, const std::string& actual) {
    static int id = 0;
    std::cout << "Test " << ++id << " (" << type << ")\n"
              << "  Input    : " << input << "\n"
              << "  Expected : " << expected << "\n"
              << "  Actual   : " << actual << "\n"
              << "  Result   : " << (expected == actual ? "PASS" : "FAIL") << "\n";
}

// High-resolution clock in milliseconds. The steady_clock of MinGW g++ 6.3 only
// ticks about once per millisecond, so Windows uses its performance counter.
inline double nowMs() {
#ifdef _WIN32
    LARGE_INTEGER ticks, frequency;
    QueryPerformanceCounter(&ticks);
    QueryPerformanceFrequency(&frequency);
    return 1000.0 * ticks.QuadPart / frequency.QuadPart;
#else
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
#endif
}

// Time of one call in milliseconds: the fastest of up to 25 batches of at least
// 2 ms. The fastest batch is the one least disturbed by other programs.
template <class F>
double timeMs(F job) {
    const double begin = nowMs();
    double best = 1e300;
    for (int batch = 0; batch < 25 && (batch < 3 || nowMs() - begin < 4000); ++batch) {
        const double start = nowMs();
        double elapsed = 0;
        long runs = 0;
        do {
            job();
            ++runs;
            elapsed = nowMs() - start;
        } while (elapsed < 2);
        if (elapsed / runs < best) best = elapsed / runs;
    }
    return best;
}

// Writing results here stops the optimiser from removing the timed work.
static volatile long long sink = 0;
