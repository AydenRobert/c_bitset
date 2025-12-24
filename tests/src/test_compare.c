#include "testing_framework.h"
#include <sched.h>

// 1. Include YOUR library first
#include "../../bitset/src/bitset.h"

// 2. Define Macros to rename Lemire's library symbols to 'lemire_...'
// This prevents the "multiple definition" errors.
#define bitset_t lemire_bitset_t
#define bitset_create lemire_bitset_create
#define bitset_create_with_capacity lemire_bitset_create_with_capacity
#define bitset_free lemire_bitset_free
#define bitset_copy lemire_bitset_copy
#define bitset_resize lemire_bitset_resize
#define bitset_grow lemire_bitset_grow
#define bitset_set lemire_bitset_set
#define bitset_set_to_value lemire_bitset_set_to_value
#define bitset_get lemire_bitset_get
#define bitset_count lemire_bitset_count
#define bitset_fill lemire_bitset_fill
#define bitset_clear lemire_bitset_clear
#define bitset_shift_left lemire_bitset_shift_left
#define bitset_shift_right lemire_bitset_shift_right
#define bitset_size_in_bytes lemire_bitset_size_in_bytes
#define bitset_size_in_bits lemire_bitset_size_in_bits
#define bitset_size_in_words lemire_bitset_size_in_words
#define bitset_minimum lemire_bitset_minimum
#define bitset_maximum lemire_bitset_maximum
#define bitset_empty lemire_bitset_empty
#define bitset_next_set_bit lemire_bitset_next_set_bit
#define bitset_next_set_bits lemire_bitset_next_set_bits
#define bitset_for_each lemire_bitset_for_each
#define bitset_print lemire_bitset_print
#define bitsets_disjoint lemire_bitsets_disjoint
#define bitsets_intersect lemire_bitsets_intersect
#define bitset_contains_all lemire_bitset_contains_all
#define bitset_union_count lemire_bitset_union_count
#define bitset_inplace_union lemire_bitset_inplace_union
#define bitset_intersection_count lemire_bitset_intersection_count
#define bitset_inplace_intersection lemire_bitset_inplace_intersection
#define bitset_difference_count lemire_bitset_difference_count
#define bitset_inplace_difference lemire_bitset_inplace_difference
#define bitset_symmetric_difference_count                                      \
    lemire_bitset_symmetric_difference_count
#define bitset_inplace_symmetric_difference                                    \
    lemire_bitset_inplace_symmetric_difference
#define bitset_trim lemire_bitset_trim

// 3. Include Lemire's implementation directly
#include "../../third_party/cbitset/include/bitset.h"
#include "../../third_party/cbitset/src/bitset.c"

// 4. Undefine everything so it doesn't mess up the rest of the file
#undef bitset_t
#undef bitset_create
#undef bitset_create_with_capacity
#undef bitset_free
#undef bitset_copy
#undef bitset_resize
#undef bitset_grow
#undef bitset_set
#undef bitset_set_to_value
#undef bitset_get
#undef bitset_count
#undef bitset_fill
#undef bitset_clear
#undef bitset_shift_left
#undef bitset_shift_right
#undef bitset_size_in_bytes
#undef bitset_size_in_bits
#undef bitset_size_in_words
#undef bitset_minimum
#undef bitset_maximum
#undef bitset_empty
#undef bitset_next_set_bit
#undef bitset_next_set_bits
#undef bitset_for_each
#undef bitset_print
#undef bitsets_disjoint
#undef bitsets_intersect
#undef bitset_contains_all
#undef bitset_union_count
#undef bitset_inplace_union
#undef bitset_intersection_count
#undef bitset_inplace_intersection
#undef bitset_difference_count
#undef bitset_inplace_difference
#undef bitset_symmetric_difference_count
#undef bitset_inplace_symmetric_difference
#undef bitset_trim

#define BENCH_BITS 1024
#define BENCH_ITERS 100000

#ifndef UNUSED
#ifdef COMPILER_MSVC
#define USUSED [[maybe_unused]]
#else
#define UNUSED __attribute__((unused))
#endif // compiler check
#endif // unused

// --- GLIBC ---
TEST_BENCH(Glibc, Set, 1000) {
    cpu_set_t my_set;
    CPU_ZERO(&my_set);

    for (u64 i = 0; i < BENCH_BITS; ++i) {
        CPU_SET(i, &my_set);
    }
    return true;
}

// --- LEMIRE ---
TEST_BENCH(Lemire, Set, 1000) {
    lemire_bitset_t *b = lemire_bitset_create();

    for (u64 i = 0; i < BENCH_BITS; ++i) {
        lemire_bitset_set(b, i);
    }

    lemire_bitset_free(b);
    return true;
}

// --- YOURS ---
TEST_BENCH(MyBitset, Set, 1000) {
    // We reuse memory to be fair (Lemire's alloc is inside the loop,
    // but yours is manual. We'll Alloc outside to test pure SET speed).
    static u64 buffer[100]; // 100 * 64 > 1024 bits
    bitset b;
    bitset_create(BENCH_BITS, 0, buffer, &b);

    for (u64 i = 0; i < BENCH_BITS; ++i) {
        bitset_set(&b, i, true);
    }

    return true;
}

/* ========================================================================
 * BENCHMARK: 2. GETTING BITS
 * ======================================================================== */

// --- GLIBC ---
TEST_BENCH(Glibc, Get, 1000) {
    cpu_set_t my_set;
    CPU_ZERO(&my_set);
    CPU_SET(500, &my_set); // Set one random bit

    UNUSED
    volatile int val; // Prevent optimization
    for (u64 i = 0; i < BENCH_BITS; ++i) {
        val = CPU_ISSET(i, &my_set);
    }
    return true;
}

// --- LEMIRE ---
TEST_BENCH(Lemire, Get, 1000) {
    lemire_bitset_t *b = lemire_bitset_create();
    lemire_bitset_set(b, 500);

    UNUSED
    volatile int val;
    for (u64 i = 0; i < BENCH_BITS; ++i) {
        val = lemire_bitset_get(b, i);
    }

    lemire_bitset_free(b);
    return true;
}

// --- YOURS ---
TEST_BENCH(MyBitset, Get, 1000) {
    static u64 buffer[100];
    bitset b;
    bitset_create(BENCH_BITS, 0, buffer, &b);
    bitset_set(&b, 500, true);

    volatile b8 val_storage;
    b8 *val_ptr =
        (b8 *)&val_storage; // Cast to bypass strict aliasing if needed

    for (u64 i = 0; i < BENCH_BITS; ++i) {
        bitset_get(&b, i, val_ptr);
    }

    return true;
}

/* ========================================================================
 * BENCHMARK: 3. POPULATION COUNT (BitCount)
 * ======================================================================== */

// --- GLIBC ---
TEST_BENCH(Glibc, Count, 10000) {
    cpu_set_t my_set;
    CPU_ZERO(&my_set);
    // Fill half
    for (int i = 0; i < BENCH_BITS; i += 2)
        CPU_SET(i, &my_set);

    UNUSED
    volatile int c;
    c = CPU_COUNT(&my_set);
    return true;
}

// --- LEMIRE ---
TEST_BENCH(Lemire, Count, 10000) {
    lemire_bitset_t *b = lemire_bitset_create();
    for (int i = 0; i < BENCH_BITS; i += 2)
        lemire_bitset_set(b, i);

    UNUSED
    volatile size_t c;
    c = lemire_bitset_count(b);

    lemire_bitset_free(b);
    return true;
}

// --- YOURS ---
TEST_BENCH(MyBitset, Count, 10000) {
    static u64 buffer[100];
    bitset b;
    bitset_create(BENCH_BITS, 0, buffer, &b);
    for (int i = 0; i < BENCH_BITS; i += 2)
        bitset_set(&b, i, true);

    u64 count;
    bitset_count(&b, &count);
    return true;
}
