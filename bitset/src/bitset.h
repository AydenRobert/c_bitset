#pragma once

#include "defines.h"

typedef struct bitset {
    u64 bit_amount;
    u64 *bits;
    u64 bit_start_offset; // default to zero
    b8 is_sub_bitset;
} bitset;

b8 bitset_create(u64 bit_amount, u64 bit_start_offset, void *memory, bitset *b);

void bitset_destroy(bitset *b);

b8 bitset_set(bitset *b, u64 bit_index, b8 set);

b8 bitset_get(bitset *b, u64 bit_index, b8 *set);

b8 bitset_fill(bitset *b, b8 set);

b8 bitset_fill_range(bitset *b, u64 bit_start_offset, u64 bit_amount, b8 set);

b8 bitset_count(bitset *b, u64 *count);

b8 bitset_count_range(bitset *b, u64 bit_start_offset, u64 bit_amount,
                      u64 *count);

b8 bitset_create_sub_bitset(bitset *b, u64 bit_start_offset, u64 bit_amount,
                            bitset *out_b);
