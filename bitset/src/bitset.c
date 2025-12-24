#include "bitset.h"

#include <stdio.h>
#include <string.h>

#define INDEX(bit_index) ((bit_index) % 64)
#define CHUNK(bit_index) ((bit_index) / 64)

#define MASK(start_offset, end_offset)                                         \
    (((1LLU << (end_offset - start_offset)) - 1) << (64 - end_offset))

#define SINGLE_MASK(bit_offset) (1ULL << (63 - bit_offset))

#define START_MASK(start_offset) ((1LLU << (64 - start_offset)) - 1)

#define END_MASK(end_offset) ((0LLU - 1) << (64 - end_offset))

#define FLOODED_VAL(set) (0LLU - ((set == true) ? 1LLU : 0))

#ifndef POPCOUNT64
#ifdef COMPILER_MSVC
#define POPCOUNT64(chunk) __popcnt64(chunk)
#else
#define POPCOUNT64(chunk) __builtin_popcountll(chunk);
#endif
#endif

#ifndef FALLTHROUGH
#ifdef COMPILER_MSVC
#define FALLTHROUGH [[fallthrough]]
#else
#define FALLTHROUGH __attribute__((fallthrough))
#endif // compiler check
#endif // fallthrough

void fill_range(u64 *bits, u64 bit_start_offset, u64 bit_amount, b8 set);
u64 count_range(u64 *bits, u64 bit_start_offset, u64 bit_amount);
void print_chunk(u64 chunk);

b8 bitset_create(u64 bit_amount, u64 bit_start_offset, void *memory,
                 bitset *b) {
    if (!bit_amount || !memory) {
        return false;
    }

    b->bit_amount = bit_amount;
    b->bit_start_offset = bit_start_offset;
    b->bits = (u64 *)memory;
    b->is_sub_bitset = false;
    return true;
}

void bitset_destroy(bitset *b) {
    if (!b) {
        return;
    }

    b->bit_amount = 0;
    b->bit_start_offset = 0;
    b->bits = 0;
    b->is_sub_bitset = false;
}

b8 bitset_set(bitset *b, u64 bit_index, b8 set) {
    if (!b || !b->bits || !b->bit_amount || bit_index >= b->bit_amount) {
        return false;
    }

    u64 total_bit_index = b->bit_start_offset + bit_index;

    u64 index = INDEX(total_bit_index);
    u64 chunk = CHUNK(total_bit_index);
    u64 mask = SINGLE_MASK(index);

    b->bits[chunk] = (b->bits[chunk] & ~mask) | (FLOODED_VAL(set) & mask);

    return true;
}

b8 bitset_get(bitset *b, u64 bit_index, b8 *set) {
    if (!b || !b->bits || !b->bit_amount || bit_index >= b->bit_amount) {
        return false;
    }

    u64 total_bit_index = b->bit_start_offset + bit_index;

    u64 index = INDEX(total_bit_index);
    u64 chunk = CHUNK(total_bit_index);
    u64 mask = SINGLE_MASK(index);

    u64 temp = b->bits[chunk] & mask;
    *set = (temp) != 0;

    return true;
}

b8 bitset_fill(bitset *b, b8 set) {
    if (!b || !b->bits || !b->bit_amount) {
        return false;
    }

    fill_range(b->bits, b->bit_start_offset, b->bit_amount, set);
    return true;
}

b8 bitset_fill_range(bitset *b, u64 bit_start_offset, u64 bit_amount, b8 set) {
    if (!b || !b->bits || !b->bit_amount || !bit_amount ||
        (bit_start_offset + bit_amount) >= b->bit_amount) {
        return false;
    }

    fill_range(b->bits, b->bit_start_offset + bit_start_offset, bit_amount,
               set);
    return true;
}

b8 bitset_count(bitset *b, u64 *count) {
    if (!b || !b->bits || !b->bit_amount) {
        return false;
    }

    *count = count_range(b->bits, b->bit_start_offset, b->bit_amount);

    return true;
}

b8 bitset_count_range(bitset *b, u64 bit_start_offset, u64 bit_amount,
                      u64 *count) {
    if (!b || !b->bits || !b->bit_amount || !bit_amount ||
        (bit_start_offset + bit_amount) >= b->bit_amount) {
        return false;
    }

    *count = count_range(b->bits, b->bit_start_offset + bit_start_offset,
                         bit_amount);

    return true;
}

b8 bitset_create_sub_bitset(bitset *b, u64 bit_start_offset, u64 bit_amount,
                            bitset *out_b) {
    if (!b || !b->bits || !b->bit_amount || !out_b || !bit_amount ||
        (bit_start_offset + bit_amount) > b->bit_amount) {
        return false;
    }

    out_b->bit_amount = bit_amount;
    out_b->bit_start_offset += bit_start_offset;
    out_b->bits = b->bits;
    out_b->is_sub_bitset = true;
    return true;
}

void fill_range(u64 *bits, u64 bit_start_offset, u64 bit_amount, b8 set) {
    u64 start_index = INDEX(bit_start_offset);
    u64 start_chunk = CHUNK(bit_start_offset);

    // If end_index == 64 -> use memset
    u64 end_index = INDEX(bit_start_offset + bit_amount);
    u64 end_chunk = CHUNK(bit_start_offset + bit_amount);

    u64 flooded = FLOODED_VAL(set);

    // Case 1: Same chunk -> not full chunk
    if (start_chunk == end_chunk) {
        u64 mask = MASK(start_index, end_index);
        bits[start_chunk] = (bits[start_chunk] & ~mask) | (flooded & mask);
        return;
    }

    // Case 2a: Start offset exists
    if (start_index != 0) {
        u64 start_mask = START_MASK(start_index);
        bits[start_chunk] =
            (bits[start_chunk] & ~start_mask) | (flooded & start_mask);
        start_chunk++;
    }

    // Case 2b: Middle exists
    if (start_chunk < end_chunk) {
        u64 difference = end_chunk - start_chunk;
        memset(&bits[start_chunk], flooded, sizeof(u64) * difference);
        start_chunk++;
    }

    // Case 2c: End offset exists
    if (end_index != 0) {
        u64 end_mask = END_MASK(end_index);
        bits[end_chunk] = (bits[end_chunk] & ~end_mask) | (flooded & end_mask);
    }
}

// TODO: support avx512
u64 count_range(u64 *bits, u64 bit_start_offset, u64 bit_amount) {
    u64 start_index = INDEX(bit_start_offset);
    u64 start_chunk = CHUNK(bit_start_offset);

    // If end_index == 64 -> use memset
    u64 end_index = INDEX(bit_start_offset + bit_amount);
    u64 end_chunk = CHUNK(bit_start_offset + bit_amount);

    // Case 1: Same chunk -> not full chunk
    if (start_chunk == end_chunk) {
        u64 mask = MASK(start_index, end_index);
        u64 chunk = (bits[start_chunk] & mask);
        return POPCOUNT64(chunk);
    }

    u64 count = 0;
    // Case 2a: Start offset exists
    if (start_index != 0) {
        u64 start_mask = START_MASK(start_index);
        u64 chunk = (bits[start_chunk] & start_mask);
        count += POPCOUNT64(chunk);
        start_chunk++;
    }

    u64 acc1 = 0, acc2 = 0, acc3 = 0, acc4 = 0, acc5 = 0, acc6 = 0, acc7 = 0,
        acc8 = 0;

    // Case 2b: Middle exists
    while ((start_chunk >> 3) < (end_chunk >> 3)) {
        acc1 += POPCOUNT64(bits[start_chunk]);
        acc2 += POPCOUNT64(bits[start_chunk + 1]);
        acc3 += POPCOUNT64(bits[start_chunk + 2]);
        acc4 += POPCOUNT64(bits[start_chunk + 3]);
        acc5 += POPCOUNT64(bits[start_chunk + 4]);
        acc6 += POPCOUNT64(bits[start_chunk + 5]);
        acc7 += POPCOUNT64(bits[start_chunk + 6]);
        acc8 += POPCOUNT64(bits[start_chunk + 7]);
        start_chunk += 8;
    }

    u64 difference = end_chunk - start_chunk;

    switch (difference) {
    case 7:
        acc7 += POPCOUNT64(bits[start_chunk + 6]);
        FALLTHROUGH;
    case 6:
        acc6 += POPCOUNT64(bits[start_chunk + 5]);
        FALLTHROUGH;
    case 5:
        acc5 += POPCOUNT64(bits[start_chunk + 4]);
        FALLTHROUGH;
    case 4:
        acc4 += POPCOUNT64(bits[start_chunk + 3]);
        FALLTHROUGH;
    case 3:
        acc3 += POPCOUNT64(bits[start_chunk + 2]);
        FALLTHROUGH;
    case 2:
        acc2 += POPCOUNT64(bits[start_chunk + 1]);
        FALLTHROUGH;
    case 1:
        acc1 += POPCOUNT64(bits[start_chunk]);
    }

    count = (acc1 + acc2 + acc3 + acc4 + acc5 + acc6 + acc7 + acc8);

    // Case 2c: End offset exists
    if (end_index != 0) {
        u64 end_mask = END_MASK(end_index);
        u64 chunk = (bits[end_chunk] & end_mask);
        count += POPCOUNT64(chunk);
    }

    return count;
}

// HACK: very slow function
void print_chunk(u64 chunk) {
    char bit_string[128];
    for (u8 i = 0; i < 64; i++) {
        u64 mask = SINGLE_MASK(i);
        bit_string[i] = ((chunk & mask) != 0) ? '1' : '0';
    }
    bit_string[64] = '\0';
    printf("CHUNK: %s\n", bit_string);
}
