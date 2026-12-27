#pragma once

#include <chrono>
#include <cstdint>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace timing {

// Some MinGW builds implement steady_clock using a coarse Windows system
// clock. QueryPerformanceCounter resolves the short solves in this experiment.
#ifdef _WIN32
using Stamp = std::int64_t;

inline Stamp now() {
    LARGE_INTEGER reading;
    QueryPerformanceCounter(&reading);
    return reading.QuadPart;
}

inline std::int64_t elapsed_ns(Stamp start) {
    const auto ticks = now() - start;
    static const double scale = [] {
        LARGE_INTEGER frequency;
        QueryPerformanceFrequency(&frequency);
        return 1e9 / frequency.QuadPart;
    }();
    return static_cast<std::int64_t>(ticks * scale);
}
#else
using Clock = std::chrono::steady_clock;
using Stamp = Clock::time_point;

inline Stamp now() {
    return Clock::now();
}

inline std::int64_t elapsed_ns(Stamp start) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(now() - start).count();
}
#endif

}  // namespace timing
