#pragma once

#ifndef NDEBUG
#include <cstdio>

#if defined(_MSC_VER)
#define SNACKER_DEBUG_BREAK() __debugbreak()
#elif defined(__clang__)
#define SNACKER_DEBUG_BREAK() __builtin_debugtrap()
#elif defined(__GNUC__)
#include <csignal>
#define SNACKER_DEBUG_BREAK() std::raise(SIGTRAP)
#else
#include <cstdlib>
#define SNACKER_DEBUG_BREAK() std::abort()
#endif

#define ASSERT(x) do { \
            if (!(x)) { \
                std::fprintf(stderr, "Assertion failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
                SNACKER_DEBUG_BREAK(); \
            } \
} while (0)
#else
#define ASSERT(x) do { (void)sizeof(x); } while (0)
#endif