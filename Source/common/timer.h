#ifndef TIMER_H
#define TIMER_H

/* Czas zegarowy w sekundach, o wysokiej rozdzielczosci. */

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static double timer_now(void)
{
    LARGE_INTEGER freq, t;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart / (double)freq.QuadPart;
}
#else
#include <time.h>

static double timer_now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}
#endif

#endif
