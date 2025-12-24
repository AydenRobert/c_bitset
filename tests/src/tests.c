#define TESTING_IMPLEMENTATION
#include "testing_framework.h"
// Adjust this include path to match your project structure relative to where
// you place this test file
#include "../../bitset/src/bitset.h"

// Helper to calculate memory requirements.
// Assuming the implementation stores bits in u64 chunks.
u64 calculate_bitset_memory_requirement(u64 bit_amount) {
    u64 u64_count = (bit_amount + 63) / 64;
    return u64_count * sizeof(u64);
}

TEST(Bitset, CreateAndSetGet) {
    u64 bit_count = 128;
    u64 mem_size = calculate_bitset_memory_requirement(bit_count);
    void *memory = test_alloc(mem_size);

    // Zero out memory to ensure clean state
    memset(memory, 0, mem_size);

    bitset b;
    ASSERT_TRUE(bitset_create(bit_count, 0, memory, &b));

    b8 val = false;

    // 1. Verify initial state (index 0)
    ASSERT_TRUE(bitset_get(&b, 0, &val));
    ASSERT_FALSE(val);

    // 2. Set specific bits (low and high range)
    ASSERT_TRUE(bitset_set(&b, 0, true));
    ASSERT_TRUE(bitset_set(&b, 100, true));

    // 3. Verify Set
    ASSERT_TRUE(bitset_get(&b, 0, &val));
    ASSERT_TRUE(val);

    ASSERT_TRUE(bitset_get(&b, 100, &val));
    ASSERT_TRUE(val);

    // 4. Verify Unset
    ASSERT_TRUE(bitset_set(&b, 0, false));
    ASSERT_TRUE(bitset_get(&b, 0, &val));
    ASSERT_FALSE(val);

    // Cleanup
    bitset_destroy(&b);
    test_free(memory, mem_size);

    return true;
}

TEST(Bitset, FillAndCount) {
    u64 bit_count = 64;
    u64 mem_size = calculate_bitset_memory_requirement(bit_count);
    void *memory = test_alloc(mem_size);
    memset(memory, 0, mem_size);

    bitset b;
    ASSERT_TRUE(bitset_create(bit_count, 0, memory, &b));

    // 1. Fill All
    ASSERT_TRUE(bitset_fill(&b, true));

    // Verify Total Count
    u64 count = 0;
    ASSERT_TRUE(bitset_count(&b, &count));
    ASSERT_EQUAL(count, 64);

    // Verify specific random bit
    b8 val;
    ASSERT_TRUE(bitset_get(&b, 32, &val));
    ASSERT_TRUE(val);

    // 2. Clear All
    ASSERT_TRUE(bitset_fill(&b, false));
    ASSERT_TRUE(bitset_count(&b, &count));
    ASSERT_EQUAL(count, 0);

    bitset_destroy(&b);
    test_free(memory, mem_size);
    return true;
}

TEST(Bitset, RangeOperations) {
    u64 bit_count = 100;
    u64 mem_size = calculate_bitset_memory_requirement(bit_count);
    void *memory = test_alloc(mem_size);
    memset(memory, 0, mem_size);

    bitset b;
    bitset_create(bit_count, 0, memory, &b);

    // Set range [10, 20) -> length 10
    // Indices set: 10, 11, ..., 19
    ASSERT_TRUE(bitset_fill_range(&b, 10, 10, true));

    // 1. Verify Global Count
    u64 count;
    ASSERT_TRUE(bitset_count(&b, &count));
    ASSERT_EQUAL(count, 10);

    // 2. Verify Boundaries
    b8 val;
    bitset_get(&b, 9, &val);
    ASSERT_FALSE(val); // Before range
    bitset_get(&b, 10, &val);
    ASSERT_TRUE(val); // Start of range
    bitset_get(&b, 19, &val);
    ASSERT_TRUE(val); // End of range
    bitset_get(&b, 20, &val);
    ASSERT_FALSE(val); // After range

    // 3. Verify Count Range
    // Check range 5 to 25 (length 20). This fully encompasses the set bits
    // (10-19).
    u64 range_count;
    ASSERT_TRUE(bitset_count_range(&b, 5, 20, &range_count));
    ASSERT_EQUAL(range_count, 10);

    // Check a partial range: 15 to 25 (length 10). Should contain
    // 15,16,17,18,19 (5 bits).
    ASSERT_TRUE(bitset_count_range(&b, 15, 10, &range_count));
    ASSERT_EQUAL(range_count, 5);

    bitset_destroy(&b);
    test_free(memory, mem_size);
    return true;
}

TEST(Bitset, SubBitset) {
    u64 bit_count = 128;
    u64 mem_size = calculate_bitset_memory_requirement(bit_count);
    void *memory = test_alloc(mem_size);
    memset(memory, 0, mem_size);

    bitset parent;
    bitset_create(bit_count, 0, memory, &parent);

    // Create sub bitset starting at index 64 of parent, with length 32
    bitset sub;
    ASSERT_TRUE(bitset_create_sub_bitset(&parent, 64, 32, &sub));

    ASSERT_TRUE(sub.is_sub_bitset);

    // 1. Set bit in Sub-bitset
    // Set index 0 of sub (physically index 64 of parent)
    ASSERT_TRUE(bitset_set(&sub, 0, true));

    // 2. Verify via Sub-bitset
    b8 val;
    ASSERT_TRUE(bitset_get(&sub, 0, &val));
    ASSERT_TRUE(val);

    // 3. Verify via Parent bitset (Aliasing check)
    ASSERT_TRUE(bitset_get(&parent, 64, &val));
    ASSERT_TRUE(val);

    // 4. Verify bounds safety (optional, depends on implementation)
    // Parent index 0 should be unaffected
    ASSERT_TRUE(bitset_get(&parent, 0, &val));
    ASSERT_FALSE(val);

    // Cleanup
    // Note: bitset_destroy on a sub_bitset usually shouldn't free the memory
    // if the logic handles is_sub_bitset correctly.
    bitset_destroy(&sub);
    bitset_destroy(&parent);
    test_free(memory, mem_size);
    return true;
}

int main(void) { run_all_tests(0); }
