#include "../Sl.hpp"
#include "Test.hpp"

using namespace Sl;

namespace { TestCase* _tests = nullptr; }

// ── Linear Allocator ──────────────────────────────────────────

TEST(test_linear_basic) {
    LinearAllocator a{1024};
    void* ptr1 = a.allocate(16);
    void* ptr2 = a.allocate(32);
    TEST_ASSERT(ptr1 != nullptr);
    TEST_ASSERT(ptr2 != nullptr);
    TEST_ASSERT((char*)ptr2 >= (char*)ptr1);
    a.cleanup();
    return true;
}

TEST(test_linear_reset_reuse) {
    LinearAllocator a{512};
    void* ptr1 = a.allocate(64);
    a.reset();
    void* ptr2 = a.allocate(64);
    TEST_ASSERT(ptr1 == ptr2);
    a.cleanup();
    return true;
}

TEST(test_linear_snapshot_rewind) {
    LinearAllocator a{1024};
    auto snap = a.snapshot();
    void* ptr1 = a.allocate(32);
    a.rewind(snap);
    void* ptr2 = a.allocate(32);
    TEST_ASSERT(ptr1 == ptr2);
    a.cleanup();
    return true;
}

TEST(test_linear_alignment) {
    LinearAllocator a{1024};
    void* ptr = a.allocate(1, 16);
    TEST_ASSERT((usize)ptr % 16 == 0);
    a.cleanup();
    return true;
}

TEST(test_linear_exhaustion) {
    LinearAllocator a{100};
    int count = 0;
    while (a.allocate(8) != nullptr)
        ++count;
    TEST_ASSERT(count < 20);
    a.cleanup();
    return true;
}

TEST(test_linear_zero_size) {
    LinearAllocator a{1024};
    void* ptr = a.allocate(0);
    TEST_ASSERT(ptr != nullptr);
    a.cleanup();
    return true;
}

TEST(test_linear_multiple_resets) {
    LinearAllocator a{256};
    a.reset();
    a.reset();
    a.cleanup();
    return true;
}

TEST(test_linear_alignment_multiple) {
    LinearAllocator a{1024};
    void* p1 = a.allocate(8, 16);
    void* p2 = a.allocate(8, 32);
    void* p3 = a.allocate(8, 64);
    TEST_ASSERT((usize)p1 % 16 == 0);
    TEST_ASSERT((usize)p2 % 32 == 0);
    TEST_ASSERT((usize)p3 % 64 == 0);
    TEST_ASSERT((char*)p2 > (char*)p1);
    TEST_ASSERT((char*)p3 > (char*)p2);
    a.cleanup();
    return true;
}

TEST(test_linear_nested_snapshots) {
    LinearAllocator a{512};
    auto snap1 = a.snapshot();
    void* p1 = a.allocate(32);
    auto snap2 = a.snapshot();
    (void)snap2;
    a.allocate(32);
    a.rewind(snap1);
    void* p3 = a.allocate(32);
    TEST_ASSERT(p1 == p3);
    a.cleanup();
    return true;
}

// ── Stack Allocator ───────────────────────────────────────────

TEST(test_stack_basic) {
    StackAllocator a{1024};
    void* p1 = a.allocate(16);
    void* p2 = a.allocate(32);
    TEST_ASSERT((char*)p2 >= (char*)p1);
    a.cleanup();
    return true;
}

TEST(test_stack_snapshot_rewind) {
    StackAllocator a{512};
    auto snap = a.snapshot();
    void* p1 = a.allocate(64);
    a.rewind(snap);
    void* p2 = a.allocate(64);
    TEST_ASSERT(p1 == p2);
    a.cleanup();
    return true;
}

TEST(test_stack_alignment) {
    StackAllocator a{1024};
    void* ptr = a.allocate(16, 32);
    TEST_ASSERT((usize)ptr % 32 == 0);
    a.cleanup();
    return true;
}

TEST(test_stack_exhaustion) {
    StackAllocator a{100};
    int count = 0;
    while (a.allocate(1) != nullptr)
        ++count;
    TEST_ASSERT(count < 120);
    a.cleanup();
    return true;
}

// ── Pool Allocator ────────────────────────────────────────────

TEST(test_pool_basic) {
    PoolAllocator a{10, 64};
    void* ptrs[15];
    for (int i = 0; i < 15; ++i)
        ptrs[i] = a.allocate(32);
    TEST_ASSERT(ptrs[9] != nullptr);
    a.cleanup();
    return true;
}

TEST(test_pool_realloc_shrink) {
    PoolAllocator a{4, 64};
    int* p1 = (int*)a.allocate(64);
    p1[0] = 42;
    int* p2 = (int*)a.reallocate(p1, 64, 32);
    TEST_ASSERT(p2 != nullptr);
    TEST_ASSERT(p2[0] == 42);
    a.cleanup();
    return true;
}

TEST(test_pool_reset) {
    PoolAllocator a{3, 64};
    void* p1 = a.allocate(32);
    a.reset();
    void* p2 = a.allocate(32);
    TEST_ASSERT(p1 == p2);
    a.cleanup();
    return true;
}

// ── Arena Allocator ───────────────────────────────────────────

TEST(test_arena_basic) {
    ArenaAllocator a{512};
    void* p1 = a.allocate(128);
    void* p2 = a.allocate(256);
    TEST_ASSERT((char*)p2 >= (char*)p1);
    a.cleanup();
    return true;
}

TEST(test_arena_grow_regions) {
    ArenaAllocator a{256};
    void* ptrs[10];
    for (int i = 0; i < 10; ++i)
        ptrs[i] = a.allocate(300);
    TEST_ASSERT(ptrs[9] != nullptr);
    a.cleanup();
    return true;
}

TEST(test_arena_snapshot_rewind) {
    ArenaAllocator a{512};
    auto snap = a.snapshot();
    void* p1 = a.allocate(64);
    a.rewind(snap);
    void* p2 = a.allocate(64);
    TEST_ASSERT(p1 == p2);
    a.cleanup();
    return true;
}

TEST(test_arena_alignment) {
    ArenaAllocator a{1024};
    void* ptr = a.allocate(1, 16);
    TEST_ASSERT((usize)ptr % 16 == 0);
    a.cleanup();
    return true;
}

TEST(test_arena_alignment_waste) {
    ArenaAllocator a{512};
    void* p1 = a.allocate(1, 8);
    void* p2 = a.allocate(1, 64);
    TEST_ASSERT((usize)p1 % 8 == 0);
    TEST_ASSERT((usize)p2 % 64 == 0);
    TEST_ASSERT((char*)p2 > (char*)p1);
    a.cleanup();
    return true;
}

TEST(test_arena_multiple_regions) {
    ArenaAllocator a{128};
    void* ptrs[20];
    for (int i = 0; i < 20; ++i)
        ptrs[i] = a.allocate(150);
    TEST_ASSERT(ptrs[19] != nullptr);
    a.cleanup();
    return true;
}

// ── Allocator cleanup safety ──────────────────────────────────

TEST(test_allocator_double_cleanup) {
    { LinearAllocator a{256}; a.allocate(32); a.cleanup(); a.cleanup(); }
    { StackAllocator a{256}; a.cleanup(); a.cleanup(); }
    { PoolAllocator a{4, 32}; a.cleanup(); a.cleanup(); }
    { ArenaAllocator a{256}; a.cleanup(); a.cleanup(); }
    return true;
}

TEST(test_allocator_default_size) {
    LinearAllocator a;
    void* ptr = a.allocate(64);
    TEST_ASSERT(ptr != nullptr);
    a.cleanup();
    return true;
}

TEST(test_allocator_reallocate) {
    LinearAllocator a{1024};
    void* p1 = a.allocate(16);
    void* p2 = a.reallocate(p1, 16, 64);
    TEST_ASSERT(p2 != nullptr);
    a.cleanup();
    return true;
}

TEST(test_stack_dealloc_order) {
    StackAllocator a{1024};
    void* p1 = a.allocate(16);
    void* p2 = a.allocate(32);
    TEST_ASSERT(p2 > p1);
    a.cleanup();
    return true;
}

TEST(test_pool_many_chunks) {
    PoolAllocator a{100, 16};
    for (int i = 0; i < 100; ++i)
        TEST_ASSERT(a.allocate(8) != nullptr);
    a.cleanup();
    return true;
}

TEST(test_arena_nested_snapshots) {
    ArenaAllocator a{512};
    auto snap1 = a.snapshot();
    a.allocate(64);
    auto snap2 = a.snapshot();
    a.allocate(64);
    a.rewind(snap2);
    void* p = a.allocate(64);
    TEST_ASSERT(p != nullptr);
    a.rewind(snap1);
    a.cleanup();
    return true;
}

void register_allocator_tests(TestRunner& runner)
{
    runner.run_all(_tests);
}
