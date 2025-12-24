/**
 * @file testing_framework.h
 * @brief A header-only unit testing, benchmarking, and memory tracking
 * framework.
 *
 * This file includes macros for test registration, assertion, and timing.
 * It relies on "defines.h" for types (u64, f64, b8, INLINE, etc.) and
 * platform detection (PLATFORM_LINUX, PLATFORM_WINDOWS).
 */

#pragma once

#include "../../bitset/src/defines.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* ========================================================================
 * ALLOCATION TRACKING
 * ======================================================================== */

#ifndef ALLOC_DEF
#define ALLOC_DEF

// Allow overriding the underlying allocator (e.g., for custom arenas)
#ifndef TEST_ALLOC
#include <stdlib.h>
#define TEST_ALLOC(size) malloc(size)
#endif

#ifndef TEST_FREE
#define TEST_FREE(ptr) free(ptr)
#endif

// STATE DECLARATION (Shared)
#ifdef TESTING_IMPLEMENTATION
u64 alloc_total = 0;
u64 alloc_current = 0;
#else
extern u64 alloc_total;
extern u64 alloc_current;
#endif

/**
 * @brief Wrapper for allocation to track memory usage stats.
 * @param size Bytes to allocate.
 * @return void* Pointer to allocated memory.
 */
INLINE void *test_alloc(u64 size) {
    alloc_total += size;
    alloc_current += size;
    return TEST_ALLOC(size);
}

/**
 * @brief Wrapper for free to track memory usage stats.
 * @param ptr Pointer to memory to free.
 * @param size Size of the memory block being freed.
 */
INLINE void test_free(void *ptr, u64 size) {
    alloc_current -= size;
    TEST_FREE(ptr);
}

// Macros for internal usage
#define ALLOC(size) test_alloc(size)
#define FREE(ptr, size) test_free(ptr, size)
#define ALLOC_TOTAL() alloc_total

/** @brief Resets the allocation counters to zero. */
#define ALLOC_RESET()                                                          \
    do {                                                                       \
        alloc_total = 0;                                                       \
        alloc_current = 0;                                                     \
    } while (0)

#endif // ALLOC_DEF

/* ========================================================================
 * TIMING & CLOCK
 * ======================================================================== */

#ifndef CLOCK_DEF
#define CLOCK_DEF

#ifdef PLATFORM_LINUX
#include <time.h>
INLINE f64 get_time(void) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (f64)now.tv_sec + (f64)now.tv_nsec * 1e-9;
}
#elif defined(PLATFORM_WINDOWS)
#include <windows.h>
static f64 clock_frequency = 0.0;
INLINE f64 get_time(void) {
    LARGE_INTEGER now_time;
    QueryPerformanceCounter(&now_time);

    // Lazy initialization of frequency
    if (clock_frequency == 0.0) {
        LARGE_INTEGER freq;
        QueryPerformanceFrequency(&freq);
        clock_frequency = 1.0 / (f64)freq.QuadPart;
    }
    return (f64)now_time.QuadPart * clock_frequency;
}
#endif // PLATFORM Check
#endif // GET_TIME macro

#ifndef GET_TIME
#define GET_TIME() get_time()

/**
 * @brief Simple stopwatch structure for benchmarking.
 */
typedef struct cclock {
    f64 start_time;
    f64 elapsed;
} cclock;

/**
 * @brief Calculates elapsed time based on start_time and current time.
 * @param clock Pointer to the clock struct.
 */
INLINE void clock_update(cclock *clock) {
    if (clock->start_time != 0) {
        clock->elapsed = GET_TIME() - clock->start_time;
    }
}

/**
 * @brief Starts the clock/resets start time.
 * @param clock Pointer to the clock struct.
 */
INLINE void clock_start(cclock *clock) {
    clock->start_time = GET_TIME();
    clock->elapsed = 0;
}

/**
 * @brief Stops the clock.
 * @param clock Pointer to the clock struct.
 */
INLINE void clock_stop(cclock *clock) { clock->start_time = 0; }

// Global clock instance for the test runner macros
#ifdef TESTING_IMPLEMENTATION
cclock test_clock = {0};
#else
extern cclock test_clock;
#endif

#define CLOCK_START() clock_start(&test_clock)
#define CLOCK_UPDATE() clock_update(&test_clock)
#define CLOCK_STOP() clock_stop(&test_clock)
#define CLOCK_GET_ELAPSED() test_clock.elapsed

#endif // CLOCK_DEF

/* ========================================================================
 * LOGGING & FORMATTING
 * ======================================================================== */

#ifndef TEST_PRINTF
#define TEST_PRINTF(message, ...) printf(message "\n", ##__VA_ARGS__)
#define TEST_PRINTF_V(message, args) vprintf(message "\n", args)
#endif

#ifndef TEST_ERRORF
// Prints errors in Red (ANSI escape codes)
#define TEST_ERRORF(message, ...)                                              \
    printf("\033[31m");                                                        \
    printf(message, ##__VA_ARGS__);                                            \
    printf("\033[0m\n")

#define TEST_ERRORF_V(message, args)                                           \
    printf("\033[31m");                                                        \
    vprintf(message, args);                                                    \
    printf("\033[0m\n")
#endif

/* ========================================================================
 * UTILITIES & REGISTRY
 * ======================================================================== */

#ifndef STRINGS_EQUAL
#define STRINGS_EQUAL(str_1, str_2) (strcmp(str_1, str_2) == 0)
#endif

#ifndef MEMORY_EQUAL
#define MEMORY_EQUAL(ptr_1, ptr_2, size) (memcmp(ptr_1, ptr_2, size) == 0)
#endif

typedef enum test_type {
    TEST_TYPE_VALIDITY,
    TEST_TYPE_BENCHMARK,
    TEST_TYPE_MEMORY,
} test_type;

typedef struct test_entry test_entry;

#define DEFAULT_BENCH_AMOUNT 10

/**
 * @brief Linked list node representing a single registered test.
 */
struct test_entry {
    const char *name;
    const char *suite;
    test_type type;
    b8 (*func)(void);

    union {
        u64 bench_amount;     // For Benchmark tests
        u64 max_memory_bytes; // For Memory tests
    };

    test_entry *next;
};

// Global registry state
#ifdef TESTING_IMPLEMENTATION
test_entry *_test_registry_head = 0;
test_entry *_test_registry_curr = 0;
#else
extern test_entry *_test_registry_head;
extern test_entry *_test_registry_curr;
#endif
/*
 * Initializer Magic:
 * Allows automatic registration of tests before main() runs.
 */
#ifdef COMPILER_MSVC
#pragma section(".CRT$XCU", read)
#define INITIALIZER(f)                                                         \
    static void __cdecl f(void);                                               \
    __declspec(allocate(".CRT$XCU")) void(__cdecl * f##_)(void) = f;           \
    static void __cdecl f(void)
#else
#define INITIALIZER(f) static void __attribute__((constructor)) f(void)
#endif

#if defined(COMPILER_MSVC)
#define debug_break() __debugbreak()
#elif defined(COMPILER_CLANG)
#define debug_break() __builtin_debugtrap()
#elif defined(COMPILER_GCC)
#define debug_break() __builtin_trap()
#else
#define debug_break() ((void)0)
#endif

/* ========================================================================
 * ASSERTIONS
 * ======================================================================== */

/**
 * @brief Internal handler for assertion failures.
 */
INLINE void test_assert_fail(const char *format, ...) {
    va_list args;
    va_start(args, format);
    TEST_ERRORF_V(format, args);
    va_end(args);
}

// -- Boolean Asserts --

#define ASSERT_TRUE(x)                                                         \
    if (!(x)) {                                                                \
        TEST_ERRORF("[Assert Failure]: Expected 'true' but got "               \
                    "'false'.\n\tLine: %d - File: %s",                         \
                    __LINE__, __FILE__);                                       \
    }

#define ASSERT_FALSE(x)                                                        \
    if (x) {                                                                   \
        TEST_ERRORF("[Assert Failure]: Expected 'false' but got "              \
                    "'true'.\n\tLine: %d - File: %s",                          \
                    __LINE__, __FILE__);                                       \
    }

// -- Equality Helpers --

#define INTERNAL_ASSERT_MESSAGE_EQUAL(x, y, format)                            \
    test_assert_fail("[Assert Failure]: Expected '" format "' and '" format    \
                     "' to be equal.\n\tLine: %d - File: %s",                  \
                     x, y, __LINE__, __FILE__)

#define INTERNAL_ASSERT_MESSAGE_NOT_EQUAL(x, y, format)                        \
    test_assert_fail("[Assert Failure]: Expected '" format "' and '" format    \
                     "' to NOT be equal.\n\tLine: %d - File: %s",              \
                     x, y, __LINE__, __FILE__)

// -- EQUAL Asserts --

// Internal generic assert for scalar types
#define INTERNAL_ASSERT_EQUAL(x, y, format)                                    \
    ((x) != (y) ? (INTERNAL_ASSERT_MESSAGE_EQUAL(x, y, format), 0) : 0)

#define ASSERT_EQUAL_STRING(x, y)                                              \
    if (!STRINGS_EQUAL(x, y)) {                                                \
        INTERNAL_ASSERT_MESSAGE_EQUAL(x, y, FORMAT_STRING);                    \
    }

#define ASSERT_EQUAL(x, y)                                                     \
    _Generic((x),                                                              \
        i8: INTERNAL_ASSERT_EQUAL(x, y, FORMAT_I8),                            \
        i16: INTERNAL_ASSERT_EQUAL(x, y, FORMAT_I16),                          \
        i32: INTERNAL_ASSERT_EQUAL(x, y, FORMAT_I32),                          \
        i64: INTERNAL_ASSERT_EQUAL(x, y, FORMAT_I64),                          \
                                                                               \
        u8: INTERNAL_ASSERT_EQUAL(x, y, FORMAT_U8),                            \
        u16: INTERNAL_ASSERT_EQUAL(x, y, FORMAT_U16),                          \
        u32: INTERNAL_ASSERT_EQUAL(x, y, FORMAT_U32),                          \
        u64: INTERNAL_ASSERT_EQUAL(x, y, FORMAT_U64),                          \
                                                                               \
        f32: INTERNAL_ASSERT_EQUAL(x, y, FORMAT_F32),                          \
        f64: INTERNAL_ASSERT_EQUAL(x, y, FORMAT_F64),                          \
                                                                               \
        char: INTERNAL_ASSERT_EQUAL(x, y, FORMAT_CHAR))

#define ASSERT_EQUAL_MEMORY(x, y, size)                                        \
    if (!MEMORY_EQUAL(x, y, size)) {                                           \
        INTERNAL_ASSERT_MESSAGE_EQUAL(x, y, FORMAT_PTR);                       \
    }

// -- NOT EQUAL Asserts --

// Internal generic assert: Fails if X == Y
#define INTERNAL_ASSERT_NOT_EQUAL(x, y, format)                                \
    ((x) == (y) ? (INTERNAL_ASSERT_MESSAGE_NOT_EQUAL(x, y, format), 0) : 0)

#define ASSERT_NOT_EQUAL_STRING(x, y)                                          \
    if (STRINGS_EQUAL(x, y)) {                                                 \
        INTERNAL_ASSERT_MESSAGE_NOT_EQUAL(x, y, FORMAT_STRING);                \
    }

#define ASSERT_NOT_EQUAL(x, y)                                                 \
    _Generic((x),                                                              \
        i8: INTERNAL_ASSERT_NOT_EQUAL(x, y, FORMAT_I8),                        \
        i16: INTERNAL_ASSERT_NOT_EQUAL(x, y, FORMAT_I16),                      \
        i32: INTERNAL_ASSERT_NOT_EQUAL(x, y, FORMAT_I32),                      \
        i64: INTERNAL_ASSERT_NOT_EQUAL(x, y, FORMAT_I64),                      \
                                                                               \
        u8: INTERNAL_ASSERT_NOT_EQUAL(x, y, FORMAT_U8),                        \
        u16: INTERNAL_ASSERT_NOT_EQUAL(x, y, FORMAT_U16),                      \
        u32: INTERNAL_ASSERT_NOT_EQUAL(x, y, FORMAT_U32),                      \
        u64: INTERNAL_ASSERT_NOT_EQUAL(x, y, FORMAT_U64),                      \
                                                                               \
        f32: INTERNAL_ASSERT_NOT_EQUAL(x, y, FORMAT_F32),                      \
        f64: INTERNAL_ASSERT_NOT_EQUAL(x, y, FORMAT_F64),                      \
                                                                               \
        char: INTERNAL_ASSERT_NOT_EQUAL(x, y, FORMAT_CHAR))

#define ASSERT_NOT_EQUAL_MEMORY(x, y, size)                                    \
    if (MEMORY_EQUAL(x, y, size)) {                                            \
        INTERNAL_ASSERT_MESSAGE_NOT_EQUAL(x, y, FORMAT_PTR);                   \
    }

/* ========================================================================
 * TEST RUNNER
 * ======================================================================== */

/**
 * @brief Internal macro to register a test into the global linked list.
 * NOTE: This uses the constructor attribute/pragma to run before main.
 */
#define REGISTER_TEST_INTERNAL(suite_param, test_param, func_ptr, test_type,   \
                               config_param)                                   \
    INITIALIZER(register_##suite_param##_##test_param) {                       \
        test_entry *entry = (test_entry *)test_alloc(sizeof(test_entry));      \
        entry->name = #test_param;                                             \
        entry->suite = #suite_param;                                           \
        entry->type = test_type;                                               \
        entry->func = func_ptr;                                                \
                                                                               \
        if (test_type == TEST_TYPE_BENCHMARK) {                                \
            entry->bench_amount = config_param;                                \
        } else if (test_type == TEST_TYPE_MEMORY) {                            \
            entry->max_memory_bytes = config_param;                            \
        }                                                                      \
                                                                               \
        entry->next = 0;                                                       \
                                                                               \
        if (_test_registry_curr != 0) {                                        \
            _test_registry_curr->next = entry;                                 \
        }                                                                      \
        _test_registry_curr = entry;                                           \
        if (!_test_registry_head) {                                            \
            _test_registry_head = entry;                                       \
        }                                                                      \
    }

// Public Macros for defining tests
#define TEST(suite, name)                                                      \
    b8 suite##_##name(void);                                                   \
    REGISTER_TEST_INTERNAL(suite, name, suite##_##name, TEST_TYPE_VALIDITY, 0) \
    b8 suite##_##name(void)

#define TEST_BENCH(suite, name, bench_amount)                                  \
    b8 suite##_##name(void);                                                   \
    REGISTER_TEST_INTERNAL(suite, name, suite##_##name, TEST_TYPE_BENCHMARK,   \
                           bench_amount)                                       \
    b8 suite##_##name(void)

#define TEST_MEM(suite, name, mem_max)                                         \
    b8 suite##_##name(void);                                                   \
    REGISTER_TEST_INTERNAL(suite, name, suite##_##name, TEST_TYPE_MEMORY,      \
                           mem_max)                                            \
    b8 suite##_##name(void)

typedef struct tests_data {
    u32 passed;
    u32 total;
} tests_data;

/**
 * @brief Iterates through the registry and executes all tests.
 *
 * @param data Optional pointer to struct to hold results.
 * @return b8 True if all tests passed, False otherwise.
 */
INLINE b8 run_all_tests(tests_data *data) {
    test_entry *current = _test_registry_head;
    u32 passed_count = 0;
    u32 total_count = 0;

    TEST_PRINTF("Starting Tests...");

    while (current) {
        TEST_PRINTF("[Test]: %s - %s", current->suite, current->name);

        b8 test_success = false;

        switch (current->type) {
        case TEST_TYPE_VALIDITY: {
            test_success = current->func();
            if (test_success) {
                TEST_PRINTF("  %-35s [PASS]", current->name);
            } else {
                TEST_ERRORF("  %-35s [FAIL]", current->name);
            }
        } break;

        case TEST_TYPE_BENCHMARK: {
            u64 count = current->bench_amount != 0 ? current->bench_amount
                                                   : DEFAULT_BENCH_AMOUNT;
            CLOCK_START();
            for (u32 i = 0; i < count; i++) {
                current->func();
            }
            CLOCK_UPDATE();
            f64 elapsed = CLOCK_GET_ELAPSED();
            TEST_PRINTF("  %-35s [TIME] %.6fs", current->name, elapsed);
            test_success =
                true; // Benchmarks technically "pass" if they don't crash
        } break;

        case TEST_TYPE_MEMORY: {
            ALLOC_RESET();
            // We don't really care about the bool return of the func in Mem
            // tests We care about the side effect (allocation)
            current->func();

            u64 total_allocated = ALLOC_TOTAL();

            if (current->max_memory_bytes &&
                total_allocated > current->max_memory_bytes) {
                TEST_ERRORF("  %-35s [MEMORY] Max: %llu | Actual: %llu",
                            current->name, current->max_memory_bytes,
                            total_allocated);
                test_success = false;
            } else {
                TEST_PRINTF("  %-35s [MEMORY] Max: %llu | Actual: %llu",
                            current->name, current->max_memory_bytes,
                            total_allocated);
                test_success = true;
            }
        } break;
        }

        if (test_success)
            passed_count++;
        total_count++;
        current = current->next;
    }

    if (data) {
        data->passed = passed_count;
        data->total = total_count;
    }

    return (passed_count == total_count);
}
