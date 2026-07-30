#include "../Sl.hpp"
#include "Test.hpp"

using namespace Sl;

namespace { TestCase* _tests = nullptr; }

TEST(test_hashmap_init_empty) {
    HashMap<int, int> map;
    TEST_ASSERT(map.is_empty());
    TEST_ASSERT(map._count == 0);
    return true;
}

TEST(test_hashmap_insert_get) {
    HashMap<int, int> map;
    map.insert(42, 100);
    int* val = map.get(42);
    TEST_ASSERT(val != nullptr);
    TEST_ASSERT(*val == 100);
    return true;
}

TEST(test_hashmap_insert_get_missing) {
    HashMap<int, int> map;
    int* val = map.get(999);
    TEST_ASSERT(val == nullptr);
    return true;
}

TEST(test_hashmap_overwrite) {
    HashMap<int, int> map;
    map.insert(1, 10);
    map.insert(1, 20);
    int* val = map.get(1);
    TEST_ASSERT(val != nullptr);
    TEST_ASSERT(*val == 20);
    return true;
}

TEST(test_hashmap_remove) {
    HashMap<int, int> map;
    map.insert(123, 456);
    bool removed = map.remove(123);
    TEST_ASSERT(removed);
    TEST_ASSERT(map.get(123) == nullptr);
    return true;
}

TEST(test_hashmap_remove_nonexistent) {
    HashMap<int, int> map;
    bool removed = map.remove(999);
    TEST_ASSERT(!removed);
    return true;
}

TEST(test_hashmap_contains) {
    HashMap<int, int> map;
    map.insert(1, 10);
    TEST_ASSERT(map.contains(1));
    TEST_ASSERT(!map.contains(2));
    return true;
}

TEST(test_hashmap_massive_insert) {
    HashMap<int, int> map;
    const int N = 1000;
    for (int i = 0; i < N; ++i)
        map.insert(i, i * 10);
    TEST_ASSERT(!map.is_empty());
    for (int i = 0; i < N; ++i) {
        int* val = map.get(i);
        TEST_ASSERT(val != nullptr);
        TEST_ASSERT(*val == i * 10);
    }
    return true;
}

TEST(test_hashmap_remove_all) {
    HashMap<int, int> map;
    map.insert(1, 10);
    map.insert(2, 20);
    map.remove(1);
    map.remove(2);
    TEST_ASSERT(map.is_empty());
    TEST_ASSERT(map._count == 0);
    return true;
}

TEST(test_hashmap_remove_every_other) {
    HashMap<int, int> map;
    for (int i = 0; i < 50; ++i)
        map.insert(i, i);
    for (int i = 0; i < 50; i += 2)
        map.remove(i);
    for (int i = 1; i < 50; i += 2) {
        int* val = map.get(i);
        TEST_ASSERT(val != nullptr);
        TEST_ASSERT(*val == i);
    }
    return true;
}

TEST(test_hashmap_strview_key) {
    HashMap<StrView, int, StrView::hash> map;
    StrView key{"hello", 5};
    map.insert(key, 42);
    int* val = map.get(key);
    TEST_ASSERT(val != nullptr);
    TEST_ASSERT(*val == 42);
    return true;
}

TEST(test_hashmap_for_each) {
    HashMap<int, int> map;
    map.insert(1, 10);
    map.insert(2, 20);
    map.insert(3, 30);
    int sum = 0;
    map.forEach([&](int k, int v) { sum += v; });
    TEST_ASSERT(sum == 60);
    return true;
}

TEST(test_hashmap_bracket_operator) {
    HashMap<int, int> map;
    map.insert(5, 50);
    int* val = map[5];
    TEST_ASSERT(val != nullptr);
    TEST_ASSERT(*val == 50);
    TEST_ASSERT(map[999] == nullptr);
    return true;
}

TEST(test_hashmap_resize) {
    HashMap<int, int> map;
    for (int i = 0; i < 500; ++i)
        map.insert(i, i);
    for (int i = 0; i < 500; ++i)
        TEST_ASSERT(*map.get(i) == i);
    return true;
}

TEST(test_hashmap_collisions) {
    HashMap<int, int> map;
    for (int i = 0; i < 32; ++i)
        map.insert(i * 32, i);
    for (int i = 0; i < 32; ++i)
        TEST_ASSERT(*map.get(i * 32) == i);
    return true;
}

TEST(test_hashmap_remove_reinsert) {
    HashMap<int, int> map;
    map.insert(1, 10);
    map.remove(1);
    map.insert(1, 20);
    TEST_ASSERT(*map.get(1) == 20);
    return true;
}

TEST(test_hashmap_double_cleanup) {
    HashMap<int, int> map;
    map.insert(1, 1);
    auto& table = map._table;
    table.cleanup();
    table.cleanup();
    return true;
}

TEST(test_hashmap_custom_options) {
    HashMapOptions opts;
    opts.initial_size = 16;
    opts.max_load = 0.90f;
    HashMap<int, int> map;
    for (int i = 0; i < 100; ++i)
        map.insert(i, i * 2);
    for (int i = 0; i < 100; ++i)
        TEST_ASSERT(*map.get(i) == i * 2);
    return true;
}

void register_hashmap_tests(TestRunner& runner)
{
    runner.run_all(_tests);
}
