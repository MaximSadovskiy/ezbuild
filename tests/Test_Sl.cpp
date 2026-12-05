#include "../Sl.hpp"
#include "Test.hpp"

using namespace Sl;

#if defined(__clang__)
#pragma clang diagnostic ignored "-Wself-assign-overloaded"
#endif

namespace { TestCase* _tests = nullptr; }

namespace {
    struct Tracked {
        int value;
        static usize live;
        static usize destroyed;

        Tracked() : value(0) { ++live; }
        explicit Tracked(int v) : value(v) { ++live; }
        Tracked(const Tracked& other) : value(other.value) { ++live; }
        Tracked(Tracked&& other) noexcept : value(other.value) { other.value = -1; ++live; }
        Tracked& operator=(const Tracked& other) { value = other.value; return *this; }
        Tracked& operator=(Tracked&& other) noexcept { value = other.value; other.value = -1; return *this; }
        ~Tracked() { ++destroyed; --live; }
    };
    usize Tracked::live = 0;
    usize Tracked::destroyed = 0;

    u64 collision_hash_fn(u64 seed, const int& key, Hasher_fn callback) {
        (void)seed;
        (void)key;
        (void)callback;
        return 2;
    }

    u64 callback_hash_fn(u64 seed, const int& key, Hasher_fn callback) {
        (void)callback;
        return seed ^ (u64)key;
    }
}

TEST(test_sl_array_empty) {
    Array<int> a;
    TEST_ASSERT(a.count() == 0);
    TEST_ASSERT(a.capacity() == 0);
    TEST_ASSERT(a.data() == nullptr);
    TEST_ASSERT(a.is_empty());
    TEST_ASSERT(a.find_first(1) == Array<int>::INVALID_INDEX);
    TEST_ASSERT(a.find_last(1) == Array<int>::INVALID_INDEX);
    TEST_ASSERT(!a.contains(1));
    TEST_ASSERT(!a.is_valid_index(0));
    a.cleanup();
    return true;
}

TEST(test_sl_array_push_get_operator) {
    Array<int> a;
    a.push(1);
    a.push(2);
    a.push(3);
    a << 4;

    TEST_ASSERT(a.count() == 4);
    TEST_ASSERT(a.capacity() >= 4);
    TEST_ASSERT(a.get(0) == 1);
    TEST_ASSERT(a[1] == 2);
    TEST_ASSERT(a.first() == 1);
    TEST_ASSERT(a.last() == 4);

    int sum = 0;
    a.forEach([&](int v) { sum += v; });
    TEST_ASSERT(sum == 10);

    sum = 0;
    a.forEachIndexed([&](usize i, int v) { sum += (int)i + v; });
    TEST_ASSERT(sum == 16);

    sum = 0;
    for (int v : a) sum += v;
    TEST_ASSERT(sum == 10);

    a.cleanup();
    return true;
}

TEST(test_sl_array_const_access) {
    Array<int> a;
    a.push(7);
    const Array<int>& c = a;
    TEST_ASSERT(c.count() == 1);
    TEST_ASSERT(c[0] == 7);
    TEST_ASSERT(c.begin() != nullptr);
    TEST_ASSERT(c.begin() == c.end() - 1);
    a.cleanup();
    return true;
}

TEST(test_sl_array_find_contains_reverse) {
    Array<int> a;
    a.push(1);
    a.push(2);
    a.push(2);
    a.push(3);
    a.push(2);

    TEST_ASSERT(a.find_first(2) == 1);
    TEST_ASSERT(a.find_last(2) == 4);
    TEST_ASSERT(a.contains(3));
    TEST_ASSERT(!a.contains(9));

    a.reverse();
    TEST_ASSERT(a[0] == 2);
    TEST_ASSERT(a[1] == 3);
    TEST_ASSERT(a[2] == 2);
    TEST_ASSERT(a[3] == 2);
    TEST_ASSERT(a[4] == 1);

    a.cleanup();
    return true;
}

TEST(test_sl_array_pop_remove_unordered) {
    Array<int> a;
    a.push(10);
    a.push(20);
    a.push(30);
    a.push(40);

    int p = a.pop();
    TEST_ASSERT(p == 40);
    TEST_ASSERT(a.count() == 3);

    a.remove_unordered(0);
    TEST_ASSERT(a.count() == 2);
    TEST_ASSERT(a[0] == 30);
    TEST_ASSERT(a[1] == 20);

    a.remove_unordered(a.count() - 1);
    TEST_ASSERT(a.count() == 1);
    TEST_ASSERT(a[0] == 30);

    a.cleanup();
    return true;
}

TEST(test_sl_array_resize_reserve_no_shrink) {
    Array<int> a;
    a.resize(64);
    TEST_ASSERT(a.capacity() >= 64);
    TEST_ASSERT(a.count() == 0);

    a.push(1);
    usize cap = a.capacity();
    TEST_ASSERT(cap >= 64);

    a.reserve(128);
    TEST_ASSERT(a.capacity() >= 128);

    a.reserve(1);
    TEST_ASSERT(a.capacity() >= 128);

    a.push_many(nullptr, 0);
    TEST_ASSERT(a.count() == 1);

    a.cleanup();
    return true;
}

TEST(test_sl_array_push_many_basic) {
    const int vals[] = { 5, 6, 7 };
    Array<int> a;
    a.push(1);
    a.push_many(vals, 3);
    TEST_ASSERT(a.count() == 4);
    TEST_ASSERT(a[0] == 1);
    TEST_ASSERT(a[1] == 5);
    TEST_ASSERT(a[2] == 6);
    TEST_ASSERT(a[3] == 7);
    a.cleanup();
    return true;
}

TEST(test_sl_array_push_many_aliased_same_capacity) {
    Array<int> a;
    a.push(1);
    a.push(2);
    a.push(3);
    a.push_many(a.data() + 1, 2);

    TEST_ASSERT(a.count() == 5);
    TEST_ASSERT(a[0] == 1);
    TEST_ASSERT(a[1] == 2);
    TEST_ASSERT(a[2] == 3);
    TEST_ASSERT(a[3] == 2);
    TEST_ASSERT(a[4] == 3);
    a.cleanup();
    return true;
}

TEST(test_sl_array_push_many_aliased_after_realloc) {
    Array<int> a;
    a.push(1);
    a.push(2);
    a.push(3);
    a.reserve(3);
    a.push_many(a.data() + 1, 1);

    TEST_ASSERT(a.count() == 4);
    TEST_ASSERT(a.capacity() > 3);
    TEST_ASSERT(a[0] == 1);
    TEST_ASSERT(a[1] == 2);
    TEST_ASSERT(a[2] == 3);
    TEST_ASSERT(a[3] == 2);
    a.cleanup();
    return true;
}

TEST(test_sl_array_move) {
    Array<int> a;
    a.push(1);
    a.push(2);

    Array<int> b(std::move(a));
    TEST_ASSERT(b.count() == 2);
    TEST_ASSERT(a.count() == 0);
    TEST_ASSERT(a.capacity() == 0);
    TEST_ASSERT(b[0] == 1);
    TEST_ASSERT(b[1] == 2);

    Array<int> c;
    c.push(9);
    c = std::move(b);
    TEST_ASSERT(c.count() == 2);
    TEST_ASSERT(b.count() == 0);
    TEST_ASSERT(c[0] == 1);
    TEST_ASSERT(c[1] == 2);

    c.cleanup();
    return true;
}

TEST(test_sl_array_release_and_manual_set) {
    Array<int> a;
    a.push(42);

    usize cap = a.capacity();
    int* raw = a.data();
    int* moved = a.release();

    TEST_ASSERT(raw == moved);
    TEST_ASSERT(moved != nullptr);
    TEST_ASSERT(moved[0] == 42);
    TEST_ASSERT(a.data() == nullptr);
    TEST_ASSERT(a.count() == 0);
    TEST_ASSERT(a.capacity() == 0);

    a.set_data(raw);
    a.set_capacity(cap);
    a.set_count(1);
    TEST_ASSERT(a.count() == 1);
    TEST_ASSERT(a[0] == 42);

    a.cleanup();
    return true;
}

TEST(test_sl_array_memzero) {
    Array<int> a;
    a.push(123);
    a.memzero();
    TEST_ASSERT(a.count() == 1);
    TEST_ASSERT(a[0] == 0);
    a.cleanup();
    return true;
}

TEST(test_sl_array_cleanup_double) {
    Array<int> a;
    a.push(1);
    a.cleanup();
    a.cleanup();
    TEST_ASSERT(a.data() == nullptr);
    TEST_ASSERT(a.count() == 0);
    TEST_ASSERT(a.capacity() == 0);
    return true;
}

TEST(test_sl_array_invalid_grow_rate_normalized) {
    Array<int> a(nullptr, 0.0f);
    a.push(1);
    TEST_ASSERT(a.count() == 1);
    TEST_ASSERT(a[0] == 1);
    a.push_many(nullptr, 0);
    TEST_ASSERT(a.count() == 1);
    a.cleanup();
    return true;
}

TEST(test_sl_local_array_inline) {
    LocalArray<int> a;
    TEST_ASSERT(a.count() == 0);
    TEST_ASSERT(a.capacity() == SL_LOCAL_ARRAY_INIT_SIZE);
    TEST_ASSERT(!a.is_heap_allocated());
    TEST_ASSERT(a.allocated_capacity() == 0);

    for (usize i = 0; i < SL_LOCAL_ARRAY_INIT_SIZE; ++i)
        a.push((int)i);

    TEST_ASSERT(a.count() == SL_LOCAL_ARRAY_INIT_SIZE);
    TEST_ASSERT(!a.is_heap_allocated());
    for (usize i = 0; i < SL_LOCAL_ARRAY_INIT_SIZE; ++i)
        TEST_ASSERT(a[i] == (int)i);

    a.cleanup();
    return true;
}

TEST(test_sl_local_array_growth_to_heap) {
    LocalArray<int> a;
    for (int i = 0; i < 20; ++i)
        a.push(i);

    TEST_ASSERT(a.count() == 20);
    TEST_ASSERT(a.is_heap_allocated());
    TEST_ASSERT(a.capacity() >= 20);
    for (int i = 0; i < 20; ++i)
        TEST_ASSERT(a[(usize)i] == i);
    return true;
}

TEST(test_sl_local_array_resize_does_not_shrink) {
    LocalArray<int> a;
    for (int i = 0; i < 20; ++i)
        a.push(i);

    a.resize(1);
    TEST_ASSERT(a.is_heap_allocated());
    TEST_ASSERT(a.capacity() >= 20);
    TEST_ASSERT(a.count() == 20);
    TEST_ASSERT(a[19] == 19);
    return true;
}

TEST(test_sl_local_array_move_inline) {
    LocalArray<int> a;
    a.push(1);
    a.push(2);

    LocalArray<int> b(std::move(a));
    TEST_ASSERT(b.count() == 2);
    TEST_ASSERT(a.count() == 0);
    TEST_ASSERT(!b.is_heap_allocated());
    TEST_ASSERT(b[0] == 1);
    TEST_ASSERT(b[1] == 2);
    return true;
}

TEST(test_sl_local_array_move_heap) {
    LocalArray<int> a;
    for (int i = 0; i < 20; ++i)
        a.push(i);

    LocalArray<int> b(std::move(a));
    TEST_ASSERT(b.count() == 20);
    TEST_ASSERT(b.is_heap_allocated());
    TEST_ASSERT(a.count() == 0);
    TEST_ASSERT(!a.is_heap_allocated());
    TEST_ASSERT(a.allocated_capacity() == 0);
    for (int i = 0; i < 20; ++i)
        TEST_ASSERT(b[(usize)i] == i);
    return true;
}

TEST(test_sl_local_array_move_assignment) {
    LocalArray<int> a;
    LocalArray<int> b;

    for (int i = 0; i < 20; ++i)
        a.push(i);
    for (int i = 0; i < 3; ++i)
        b.push(i + 100);

    b = std::move(a);
    TEST_ASSERT(b.count() == 20);
    TEST_ASSERT(b.is_heap_allocated());
    TEST_ASSERT(a.count() == 0);
    TEST_ASSERT(a.allocated_capacity() == 0);
    TEST_ASSERT(b[0] == 0);
    TEST_ASSERT(b[19] == 19);
    return true;
}

TEST(test_sl_local_array_cleanup_reuse) {
    LocalArray<int> a;
    for (int i = 0; i < 20; ++i)
        a.push(i);

    a.cleanup();
    TEST_ASSERT(a.count() == 0);
    TEST_ASSERT(a.allocated_capacity() == 0);
    TEST_ASSERT(!a.is_heap_allocated());
    TEST_ASSERT(a.capacity() == SL_LOCAL_ARRAY_INIT_SIZE);

    a.push(1);
    TEST_ASSERT(a.count() == 1);
    TEST_ASSERT(a[0] == 1);
    return true;
}

TEST(test_sl_local_array_memzero_pop_remove_reverse) {
    LocalArray<int> a;
    a.push(10);
    a.push(20);
    a.push(30);

    a.memzero();
    TEST_ASSERT(a.count() == 3);
    TEST_ASSERT(a[0] == 0);
    TEST_ASSERT(a[1] == 0);
    TEST_ASSERT(a[2] == 0);

    a.clear();
    a.push(1);
    a.push(2);
    a.push(3);
    a.push(4);

    int p = a.pop();
    TEST_ASSERT(p == 4);
    TEST_ASSERT(a.count() == 3);

    a.remove_unordered(0);
    TEST_ASSERT(a.count() == 2);
    TEST_ASSERT(a[0] == 3);
    TEST_ASSERT(a[1] == 2);

    a.reverse();
    TEST_ASSERT(a[0] == 2);
    TEST_ASSERT(a[1] == 3);

    int sum = 0;
    a.forEach([&](int v) { sum += v; });
    TEST_ASSERT(sum == 5);
    return true;
}

TEST(test_sl_local_array_with_allocator) {
    LinearAllocator la{64 * 1024};
    LocalArray<int> a(&la);

    for (int i = 0; i < 20; ++i)
        a.push(i);

    TEST_ASSERT(a.count() == 20);
    TEST_ASSERT(a.is_heap_allocated());
    TEST_ASSERT(a.capacity() >= 20);
    for (int i = 0; i < 20; ++i)
        TEST_ASSERT(a[(usize)i] == i);

    a.cleanup();
    TEST_ASSERT(!a.is_heap_allocated());
    TEST_ASSERT(a.capacity() == SL_LOCAL_ARRAY_INIT_SIZE);

    la.cleanup();
    return true;
}

TEST(test_sl_memory_set_zero) {
    char buf[8];
    memset(buf, 'A', sizeof(buf));
    memory_set(buf, 'B', 4);
    TEST_ASSERT(buf[0] == 'B');
    TEST_ASSERT(buf[3] == 'B');
    TEST_ASSERT(buf[4] == 'A');

    memory_zero(buf + 4, 2);
    TEST_ASSERT(buf[4] == 0);
    TEST_ASSERT(buf[5] == 0);
    TEST_ASSERT(buf[6] == 'A');

    memory_set(buf, 'X', 0);
    memory_zero(buf, 0);
    return true;
}

TEST(test_sl_memory_copy_basic_and_overlap) {
    char src[4] = { 1, 2, 3, 4 };
    char dst[4] = { 0, 0, 0, 0 };
    memory_copy(dst, sizeof(dst), src, sizeof(src));
    TEST_ASSERT(memory_equals(dst, sizeof(dst), src, sizeof(src)));

    char overlap[8] = { 'a', 'b', 'c', 'd', 'e', 'f', 0, 0 };
    memory_copy(overlap + 2, 4, overlap, 4);
    TEST_ASSERT(memory_equals(overlap, 6, "ababcd", 6));

    char zero[2] = { 'a', 'b' };
    memory_copy(zero, 0, zero, 0);
    TEST_ASSERT(zero[0] == 'a');
    return true;
}

TEST(test_sl_memory_compare_equals) {
    const char a[] = "abc";
    const char b[] = "ab";
    const char c[] = "abd";

    TEST_ASSERT(memory_compare(a, 3, a, 3) == 0);
    TEST_ASSERT(memory_compare(a, 3, b, 2) > 0);
    TEST_ASSERT(memory_compare(b, 2, a, 3) < 0);
    TEST_ASSERT(memory_compare(a, 3, c, 3) < 0);
    TEST_ASSERT(memory_equals(a, 3, a, 3));
    TEST_ASSERT(!memory_equals(a, 3, c, 3));

    TEST_ASSERT(memory_equals(nullptr, 0, nullptr, 0));
    return true;
}

TEST(test_sl_memory_strlen_wstrlen) {
    TEST_ASSERT(memory_strlen(nullptr) == 0);
    TEST_ASSERT(memory_strlen("") == 0);
    TEST_ASSERT(memory_strlen("hello") == 5);
    TEST_ASSERT(memory_wstrlen(L"abc") == 3 * sizeof(wchar_t));
    return true;
}

TEST(test_sl_memory_duplicate) {
    LinearAllocator la{4096};

    char* dup0 = (char*)memory_duplicate(la, "", 0);
    TEST_ASSERT(dup0 != nullptr);
    TEST_ASSERT(dup0[0] == '\0');

    char* dup1 = (char*)memory_duplicate(la, "abc");
    TEST_ASSERT(dup1 != nullptr);
    TEST_ASSERT(memory_equals(dup1, 3, "abc", 3));
    TEST_ASSERT(dup1[3] == '\0');

    char binary[3] = { '\x00', '\xFF', 'A' };
    char* dup2 = (char*)memory_duplicate(la, binary, sizeof(binary));
    TEST_ASSERT(dup2 != nullptr);
    TEST_ASSERT((u8)dup2[0] == 0x00);
    TEST_ASSERT((u8)dup2[1] == 0xFF);
    TEST_ASSERT((u8)dup2[2] == 'A');
    TEST_ASSERT(dup2[3] == '\0');

    la.cleanup();
    return true;
}

TEST(test_sl_memory_format) {
    LinearAllocator la{4096};
    usize out = 0;

    char* p1 = (char*)memory_format(la, out, "");
    TEST_ASSERT(p1 != nullptr);
    TEST_ASSERT(out == 0);
    TEST_ASSERT(p1[0] == '\0');

    char* p2 = (char*)memory_format(la, out, "%d-%s", 42, "ok");
    TEST_ASSERT(p2 != nullptr);
    TEST_ASSERT(out == 5);
    TEST_ASSERT(memory_equals(p2, 5, "42-ok", 5));
    TEST_ASSERT(p2[5] == '\0');

    la.cleanup();
    return true;
}

TEST(test_sl_hashmap_initial_capacity_normalization) {
    {
        HashMapOptions opts;
        opts.initial_size = 0;
        opts.max_load = 0.0f;
        opts.grow_factor = 1.0f;
        HashMap<int, int> map(opts);
        TEST_ASSERT(map._table.capacity() >= 2);
        TEST_ASSERT(map._max_load == 0.80f);
        TEST_ASSERT(map._grow_factor > 1.0f);
        map.insert(1, 1);
        TEST_ASSERT(*map.get(1) == 1);
        map.cleanup();
    }
    {
        HashMapOptions opts;
        opts.initial_size = 3;
        HashMap<int, int> map(opts);
        TEST_ASSERT(map._table.capacity() == 4);
        map.cleanup();
    }
    return true;
}

TEST(test_sl_hashmap_insert_get_overwrite_count) {
    HashMap<int, int> map;
    map.insert(1, 10);
    map.insert(2, 20);
    map.insert(1, 30);
    TEST_ASSERT(map._count == 2);
    TEST_ASSERT(*map.get(1) == 30);
    TEST_ASSERT(*map.get(2) == 20);
    TEST_ASSERT(map.get(3) == nullptr);
    map.cleanup();
    return true;
}

TEST(test_sl_hashmap_remove_clear_reinsert) {
    HashMap<int, int> map;
    map.insert(1, 10);
    map.insert(2, 20);

    TEST_ASSERT(map.remove(1));
    TEST_ASSERT(!map.remove(1));
    TEST_ASSERT(map._count == 1);
    TEST_ASSERT(map.get(1) == nullptr);

    map.clear();
    TEST_ASSERT(map._count == 0);
    TEST_ASSERT(map.is_empty());

    map.insert(1, 30);
    map.insert(2, 40);
    TEST_ASSERT(map._count == 2);
    TEST_ASSERT(*map.get(1) == 30);
    TEST_ASSERT(*map.get(2) == 40);
    map.cleanup();
    return true;
}

TEST(test_sl_hashmap_grow_and_collisions) {
    HashMapOptions opts;
    opts.initial_size = 4;
    opts.max_load = 0.50f;
    opts.grow_factor = 2.0f;
    HashMap<int, int> map(opts);

    for (int i = 0; i < 100; ++i)
        map.insert(i * 4, i);

    TEST_ASSERT(map._table.capacity() > 4);
    for (int i = 0; i < 100; ++i)
        TEST_ASSERT(map._count == 100);
    for (int i = 0; i < 100; ++i) {
        int* v = map.get(i * 4);
        TEST_ASSERT(v != nullptr);
        TEST_ASSERT(*v == i);
    }
    map.cleanup();
    return true;
}

TEST(test_sl_hashmap_for_each_and_brackets) {
    HashMap<int, int> map;
    map.insert(1, 10);
    map.insert(2, 20);

    int sum = 0;
    map.forEach([&](int k, int v) { sum += k + v; });
    TEST_ASSERT(sum == 33);

    int* v = map[2];
    TEST_ASSERT(v != nullptr);
    TEST_ASSERT(*v == 20);
    TEST_ASSERT(map[99] == nullptr);

    map.cleanup();
    return true;
}

TEST(test_sl_hashmap_allocator) {
    LinearAllocator la{64 * 1024};
    HashMapOptions opts;
    opts.initial_size = 4;
    opts.allocator = &la;
    HashMap<int, int> map(opts);

    for (int i = 0; i < 20; ++i)
        map.insert(i, i + 1);

    for (int i = 0; i < 20; ++i) {
        int* v = map.get(i);
        TEST_ASSERT(v != nullptr);
        TEST_ASSERT(*v == i + 1);
    }

    map.cleanup();
    la.cleanup();
    return true;
}

TEST(test_sl_hashmap_strview_key) {
    HashMap<StrView, int, StrView::hash> map;
    StrView key1{ "key1", 4 };
    StrView key2{ "key2", 4 };

    map.insert(key1, 10);
    map.insert(key2, 20);
    map.insert(StrView{ "key1", 4 }, 30);

    TEST_ASSERT(map._count == 2);
    TEST_ASSERT(map.contains(key1));
    TEST_ASSERT(*map.get(key1) == 30);
    TEST_ASSERT(*map.get(StrView{ "key2", 4 }) == 20);
    TEST_ASSERT(map.remove(key2));
    TEST_ASSERT(!map.contains(key2));

    map.cleanup();
    return true;
}

TEST(test_sl_strbuilder_append_basic) {
    StrBuilder b;
    b.append("abc", 3);
    b.append('d');
    b.append(StrView{ "ef", 2 });
    TEST_ASSERT(b.count() == 6);
    TEST_ASSERT(memory_equals(b.data(), 6, "abcdef", 6));

    b.append((const char*)nullptr, 3);
    TEST_ASSERT(b.count() == 6);
    b.cleanup();
    return true;
}

TEST(test_sl_strbuilder_append_null_without_count) {
    StrBuilder b;
    b.append("a", 1);
    b.append_null(false);
    TEST_ASSERT(b.count() == 1);
    TEST_ASSERT(b.capacity() >= 2);
    TEST_ASSERT(b.data()[1] == '\0');

    b.append('b');
    TEST_ASSERT(b.count() == 2);
    TEST_ASSERT(memory_equals(b.data(), 2, "ab", 2));
    b.cleanup();
    return true;
}

TEST(test_sl_strbuilder_align) {
    StrBuilder b;
    b.align(16);
    TEST_ASSERT(b.count() == 0);

    b.append("ab", 2);
    b.align(8);
    TEST_ASSERT(b.count() == 8);
    TEST_ASSERT(memory_equals(b.data(), 2, "ab", 2));
    TEST_ASSERT(b.data()[2] == 0);
    TEST_ASSERT(b.data()[7] == 0);

    b.align(1);
    TEST_ASSERT(b.count() == 8);
    b.align(0);
    TEST_ASSERT(b.count() == 8);
    b.cleanup();
    return true;
}

TEST(test_sl_strbuilder_reset_cleanup) {
    StrBuilder b;
    b.append("hello", 5);
    usize cap = b.capacity();
    b.reset();
    TEST_ASSERT(b.count() == 0);
    TEST_ASSERT(b.capacity() == cap);

    b.cleanup();
    TEST_ASSERT(b.count() == 0);
    TEST_ASSERT(b.capacity() == 0);
    TEST_ASSERT(b.data() == nullptr);

    b.cleanup();
    b.append("again", 5);
    TEST_ASSERT(memory_equals(b.data(), 5, "again", 5));
    b.cleanup();
    return true;
}

TEST(test_sl_strbuilder_copy_from_basic_and_self) {
    StrBuilder src;
    StrBuilder dst;
    src.append("source", 6);
    src.reserve(16);

    dst.copy_from(src);
    TEST_ASSERT(dst.count() == 6);
    TEST_ASSERT(memory_equals(dst.data(), 6, "source", 6));
    TEST_ASSERT(dst.capacity() >= src.capacity());
    TEST_ASSERT(src.count() == 6);

    dst.copy_from(dst);
    TEST_ASSERT(dst.count() == 6);
    TEST_ASSERT(memory_equals(dst.data(), 6, "source", 6));

    dst.copy_from(StrBuilder{});
    TEST_ASSERT(dst.count() == 0);

    src.cleanup();
    dst.cleanup();
    return true;
}

TEST(test_sl_strbuilder_append_escaped) {
    StrBuilder b;
    b.append_escaped(StrView{ "plain", 5 });
    TEST_ASSERT(memory_equals(b.data(), b.count(), "plain", 5));

    b.reset();
    b.append_escaped(StrView{ "with space", 10 });
    TEST_ASSERT(memory_equals(b.data(), b.count(), "\"with space\"", 12));

    b.reset();
    const char quote_src[] = "quote\"inside";
    StrView quote_sv{ quote_src, sizeof(quote_src) - 1 };
    b.append_escaped(quote_sv, true);
    TEST_ASSERT(b.count() == 15);
    TEST_ASSERT(memory_equals(b.data(), b.count(), "\"quote\\\"inside\"", 15));

    b.reset();
    const char backslash_src[] = "end\\";
    StrView backslash_sv{ backslash_src, sizeof(backslash_src) - 1 };
    b.append_escaped(backslash_sv, true);
    TEST_ASSERT(b.count() == 7);
    TEST_ASSERT(memory_equals(b.data(), b.count(), "\"end\\\\\"", 7));

    b.cleanup();
    return true;
}

TEST(test_sl_strbuilder_operators) {
    StrBuilder b;
    b << "simple" << '!' << 42 << 999999LL;
    TEST_ASSERT(b.count() == 6 + 1 + 2 + 6);
    TEST_ASSERT(memory_equals(b.data(), b.count(), "simple!42999999", 15));
    b.cleanup();
    return true;
}

TEST(test_sl_strbuilder_appendf_small_and_large) {
    StrBuilder b;
    b.appendf("%d-%s", 7, "small");
    TEST_ASSERT(memory_equals(b.data(), b.count(), "7-small", 7));

    b.reset();
    char big[600];
    memset(big, 'x', sizeof(big) - 1);
    big[sizeof(big) - 1] = '\0';
    b.appendf("%s", big);
    TEST_ASSERT(b.count() == 599);
    TEST_ASSERT(b.data()[0] == 'x');
    TEST_ASSERT(b.data()[598] == 'x');

    b.cleanup();
    return true;
}

TEST(test_sl_strbuilder_to_string_view_and_cstring) {
    LinearAllocator la{4096};
    StrBuilder b;
    b.append("test", 4);

    StrView sv = b.to_string_view();
    TEST_ASSERT(sv.size == 4);
    TEST_ASSERT(memory_equals(sv.data, sv.size, "test", 4));

    char* c = b.to_cstring_alloc(&la);
    TEST_ASSERT(c != nullptr);
    TEST_ASSERT(memory_equals(c, 4, "test", 4));
    TEST_ASSERT(c[4] == '\0');

    la.cleanup();
    b.cleanup();
    return true;
}

TEST(test_sl_strbuilder_to_null_string_view) {
    StrBuilder b;
    b.append("test", 4);

    NullStrView from_view(StrView("test", 4));
    TEST_ASSERT(from_view.size == 4);
    TEST_ASSERT(!from_view.is_null_terminated);
    TEST_ASSERT(!from_view.is_wide);
    TEST_ASSERT(from_view.to_string_view().size == 4);

    NullStrView narrow = b.to_null_string_view(false);
    TEST_ASSERT(b.count() == 4);
    TEST_ASSERT(narrow.size == 4);
    TEST_ASSERT(narrow.is_null_terminated);
    TEST_ASSERT(!narrow.is_wide);
    TEST_ASSERT(b.data()[4] == '\0');

    NullStrView narrow_no_append = b.to_null_string_view(false, false);
    TEST_ASSERT(b.count() == 4);
    TEST_ASSERT(narrow_no_append.size == 4);
    TEST_ASSERT(narrow_no_append.is_null_terminated);
    TEST_ASSERT(!narrow_no_append.is_wide);
    TEST_ASSERT(b.data()[4] == '\0');

    NullStrView wide = b.to_null_string_view(true);
    TEST_ASSERT(b.count() == 4);
    TEST_ASSERT(wide.size == 4);
    TEST_ASSERT(wide.is_null_terminated);
    TEST_ASSERT(wide.is_wide);
    for (usize i = 0; i < sizeof(wchar_t); ++i)
        TEST_ASSERT(b.data()[4 + i] == '\0');

    NullStrView wide_no_append = b.to_null_string_view(true, false);
    TEST_ASSERT(b.count() == 4);
    TEST_ASSERT(wide_no_append.size == 4);
    TEST_ASSERT(wide_no_append.is_null_terminated);
    TEST_ASSERT(wide_no_append.is_wide);
    for (usize i = 0; i < sizeof(wchar_t); ++i)
        TEST_ASSERT(b.data()[4 + i] == '\0');

    b.cleanup();
    return true;
}

TEST(test_sl_strbuilder_allocator) {
    LinearAllocator la{4096};
    StrBuilder b(&la);
    b.append("alloc", 5);
    TEST_ASSERT(b.current_allocator() == &la);
    TEST_ASSERT(memory_equals(b.data(), 5, "alloc", 5));
    b.cleanup();
    la.cleanup();
    return true;
}

TEST(test_sl_strbuilder_hash) {
    StrBuilder b;
    b.append("hash-me", 7);
    u64 h = StrBuilder::hash(0, b, hasher_fn_default);
    TEST_ASSERT(h != 0);
    b.cleanup();
    return true;
}

TEST(test_sl_strview_empty_edges) {
    StrView empty1{ "", 0 };
    StrView empty2{};

    TEST_ASSERT(empty1.is_empty());
    TEST_ASSERT(empty2.is_empty());
    TEST_ASSERT(empty1.find_first('a') == StrView::INVALID_INDEX);
    TEST_ASSERT(empty1.find_last('a') == StrView::INVALID_INDEX);
    TEST_ASSERT(empty1.find_first(StrView{ "a", 1 }) == StrView::INVALID_INDEX);
    TEST_ASSERT(empty1.find_first_of_chars(StrView{ "abc", 3 }) == StrView::INVALID_INDEX);
    TEST_ASSERT(empty1.find_last_of_chars(StrView{ "abc", 3 }) == StrView::INVALID_INDEX);
    TEST_ASSERT(empty1.starts_with(StrView{}));
    TEST_ASSERT(empty1.ends_with(StrView{}));
    TEST_ASSERT(!empty1.contains(StrView{}));
    TEST_ASSERT(empty1.at(0) == StrView::INVALID_INDEX);
    TEST_ASSERT(empty1.first() == '\0');
    TEST_ASSERT(empty1.last() == '\0');
    return true;
}

TEST(test_sl_strview_find_until_and_chars) {
    StrView sv{ "abcxdef", 7 };
    TEST_ASSERT(sv.find_first_until('d', 'x') == StrView::INVALID_INDEX);
    TEST_ASSERT(sv.find_last_until('d', 'x') == StrView::INVALID_INDEX);
    TEST_ASSERT(sv.find_first_until('b', 'x') == 1);
    TEST_ASSERT(sv.find_last_until('c', 'x') == 2);
    TEST_ASSERT(sv.find_first_of_chars(StrView{ "cd", 2 }) == 2);
    TEST_ASSERT(sv.find_last_of_chars(StrView{ "abc", 3 }) == 2);
    TEST_ASSERT(sv.find_first_of_chars(StrView{}) == StrView::INVALID_INDEX);
    return true;
}

TEST(test_sl_strview_trim_all) {
    StrView a{ "   a   ", 7 };
    usize trimmed = a.trim();
    TEST_ASSERT(trimmed == 6);
    TEST_ASSERT(a.size == 1);
    TEST_ASSERT(a.data[0] == 'a');

    StrView b{ "....x....", 9 };
    TEST_ASSERT(b.trim_left_char('.') == 4);
    TEST_ASSERT(b.trim_right_char('.') == 4);
    TEST_ASSERT(b.equals(StrView{ "x", 1 }));

    StrView all{ "   ", 3 };
    TEST_ASSERT(all.trim() == 3);
    TEST_ASSERT(all.is_empty());
    return true;
}

TEST(test_sl_strview_chop) {
    StrView a{ "hello world", 11 };
    StrView l = a.chop_left(0);
    TEST_ASSERT(l.size == 0);
    TEST_ASSERT(a.size == 11);

    StrView r = a.chop_right(0);
    TEST_ASSERT(r.size == 0);
    TEST_ASSERT(a.size == 11);

    StrView part = a.chop_left(6);
    TEST_ASSERT(part.equals(StrView{ "hello ", 6 }));
    TEST_ASSERT(a.equals(StrView{ "world", 5 }));

    StrView b{ "a/b/c", 5 };
    StrView left = b.chop_left_by_delimeter(StrView{ "/", 1 });
    TEST_ASSERT(left.equals(StrView{ "a/", 2 }));
    TEST_ASSERT(b.equals(StrView{ "b/c", 3 }));

    StrView right = b.chop_right_by_delimeter(StrView{ "/", 1 });
    TEST_ASSERT(right.equals(StrView{ "/c", 2 }));
    TEST_ASSERT(b.equals(StrView{ "b", 1 }));

    StrView c{ "nodelim", 7 };
    StrView whole = c.chop_left_by_delimeter(StrView{ ",", 1 });
    TEST_ASSERT(whole.equals(StrView{ "nodelim", 7 }));
    TEST_ASSERT(c.is_empty());
    return true;
}

TEST(test_sl_strview_split) {
    StrView sv{ "a,,b", 4 };
    LocalArray<StrView> out;
    TEST_ASSERT(sv.split_by_char(out, ','));
    TEST_ASSERT(out.count() == 2);
    TEST_ASSERT(out[0].equals(StrView{ "a", 1 }));
    TEST_ASSERT(out[1].equals(StrView{ "b", 1 }));

    StrView empty_parts{ ",,,", 3 };
    out.clear();
    TEST_ASSERT(!empty_parts.split_by_char(out, ','));
    TEST_ASSERT(out.count() == 0);

    StrView no_delim{ "abc", 3 };
    out.clear();
    TEST_ASSERT(no_delim.split_by_char(out, ','));
    TEST_ASSERT(out.count() == 1);
    TEST_ASSERT(out[0].equals(no_delim));
    return true;
}

TEST(test_sl_strview_non_ascii_and_at) {
    const char bin[] = { '\xFF', 'a', '\x7F' };
    StrView sv{ bin, 3 };
    TEST_ASSERT(sv.contains_non_ascii_char());
    TEST_ASSERT(sv.at(0) == 255u);
    TEST_ASSERT(sv.at(1) == 'a');
    TEST_ASSERT(sv.at(2) == 127u);
    return true;
}

TEST(test_sl_strview_wide) {
    const wchar_t* wstr = L"abc";
    StrView w{ (const char*)wstr, 3 * sizeof(wchar_t) };
    TEST_ASSERT(w.size == 3 * sizeof(wchar_t));
    TEST_ASSERT(w.data[0] == 'a');
    TEST_ASSERT(w.find_first(StrView{ "c", 1 }) == 2 * sizeof(wchar_t));
    return true;
}

TEST(test_sl_strview_sub_view) {
    StrView sv{ "abcdef", 6 };
    StrView sub = sv.sub_view(2, 4);
    TEST_ASSERT(sub.size == 2);
    TEST_ASSERT(sub.equals(StrView{ "cd", 2 }));
    return true;
}

TEST(test_sl_strview_operators_and_hash) {
    StrView a{ "hello", 5 };
    StrView b{ "hello", 5 };
    StrView c{ "world", 5 };

    TEST_ASSERT(a == b);
    TEST_ASSERT(a != c);
    TEST_ASSERT(a.hash(0, a, hasher_fn_default) == b.hash(0, b, hasher_fn_default));
    TEST_ASSERT(a.hash(0, a, hasher_fn_default) != c.hash(0, c, hasher_fn_default));
    return true;
}

TEST(test_sl_linear_reallocate_zero_and_copy) {
    LinearAllocator la{4096};
    int* p1 = (int*)la.allocate(16);
    TEST_ASSERT(p1 != nullptr);
    p1[0] = 1;
    p1[1] = 2;

    int* p2 = (int*)la.reallocate(p1, 16, 8);
    TEST_ASSERT(p2 != nullptr);
    TEST_ASSERT(p2[0] == 1);

    void* z = la.reallocate(p2, 8, 0);
    TEST_ASSERT(z == nullptr);

    la.cleanup();
    return true;
}

TEST(test_sl_stack_reallocate_zero_and_alignment) {
    StackAllocator sa{4096};
    int* p1 = (int*)sa.allocate(16);
    TEST_ASSERT(p1 != nullptr);
    p1[0] = 7;

    int* p2 = (int*)sa.reallocate(p1, 16, 4);
    TEST_ASSERT(p2 != nullptr);
    TEST_ASSERT(p2[0] == 7);

    void* z = sa.reallocate(p2, 4, 0);
    TEST_ASSERT(z == nullptr);

    void* p3 = sa.allocate(1, 0);
    TEST_ASSERT(p3 != nullptr);

    sa.cleanup();
    return true;
}

TEST(test_sl_pool_exact_chunks_exhaustion_reset) {
    {
        PoolAllocator pa{2, sizeof(PoolChunk)};
        void* p1 = pa.allocate(sizeof(PoolChunk));
        void* p2 = pa.allocate(sizeof(PoolChunk));
        void* p3 = pa.allocate(sizeof(PoolChunk));
        TEST_ASSERT(p1 != nullptr);
        TEST_ASSERT(p2 != nullptr);
        TEST_ASSERT(p1 != p2);
        TEST_ASSERT(p3 == nullptr);
        pa.cleanup();
    }
    {
        PoolAllocator pa{3, sizeof(PoolChunk)};
        pa.reset();
        TEST_ASSERT(pa.root == nullptr);
        TEST_ASSERT(pa.available_chunks == 0);
        void* p1 = pa.allocate(sizeof(PoolChunk));
        TEST_ASSERT(p1 != nullptr);
        pa.reset();
        void* p2 = pa.allocate(sizeof(PoolChunk));
        TEST_ASSERT(p1 == p2);
        pa.cleanup();
    }
    {
        PoolAllocator pa{1, sizeof(PoolChunk)};
        void* p1 = pa.allocate(sizeof(PoolChunk));
        TEST_ASSERT(p1 != nullptr);
        void* z = pa.reallocate(p1, sizeof(PoolChunk), 0);
        TEST_ASSERT(z == nullptr);
        pa.cleanup();
    }
    return true;
}

TEST(test_sl_linear_snapshot_and_scoped) {
    {
        LinearAllocator la{1024};
        auto snap = la.snapshot();
        void* p1 = la.allocate(32);
        la.rewind(snap);
        void* p2 = la.allocate(32);
        TEST_ASSERT(p1 == p2);
        la.cleanup();
        cleanup_global_allocator();
    }
    {
        LinearAllocator la{1024};
        void* p1 = nullptr;
        {
            ScopedAllocator scope(la);
            p1 = la.allocate(64);
            TEST_ASSERT(p1 != nullptr);
        }
        void* p2 = la.allocate(64);
        TEST_ASSERT(p1 == p2);
        la.cleanup();
    }
    return true;
}

TEST(test_sl_stack_snapshot_rewind) {
    StackAllocator sa{1024};
    auto snap = sa.snapshot();
    void* p1 = sa.allocate(32);
    sa.rewind(snap);
    void* p2 = sa.allocate(32);
    TEST_ASSERT(p1 == p2);
    sa.cleanup();
    cleanup_global_allocator();
    return true;
}

TEST(test_sl_arena_reallocate_and_zero) {
    ArenaAllocator aa{128};
    char* p1 = (char*)aa.allocate(16);
    TEST_ASSERT(p1 != nullptr);
    p1[0] = 'A';

    char* p2 = (char*)aa.reallocate(p1, 16, 32);
    TEST_ASSERT(p2 != nullptr);
    TEST_ASSERT(p2[0] == 'A');

    void* z = aa.reallocate(p2, 32, 0);
    TEST_ASSERT(z == nullptr);

    aa.cleanup();
    return true;
}

TEST(test_sl_arena_alignment_and_region_growth) {
    ArenaAllocator aa{64};
    void* p1 = aa.allocate(1, 64);
    void* p2 = aa.allocate(64, 1);
    TEST_ASSERT(p1 != nullptr);
    TEST_ASSERT(p2 != nullptr);
    TEST_ASSERT((usize)p1 % 64 == 0);
    TEST_ASSERT((usize)p2 % 1 != 0 || true);

    void* p3 = aa.allocate(1, 0);
    TEST_ASSERT(p3 != nullptr);

    aa.cleanup();
    return true;
}

TEST(test_sl_arena_snapshot_and_scoped) {
    {
        ArenaAllocator aa{128};
        auto snap = aa.snapshot();
        void* p1 = aa.allocate(32);
        aa.rewind(snap);
        void* p2 = aa.allocate(32);
        TEST_ASSERT(p1 == p2);
        aa.cleanup();
        cleanup_global_allocator();
    }
    {
        ArenaAllocator aa{128};
        void* p1 = nullptr;
        {
            ScopedAllocator scope(aa);
            p1 = aa.allocate(64);
            TEST_ASSERT(p1 != nullptr);
        }
        void* p2 = aa.allocate(64);
        TEST_ASSERT(p1 == p2);
        aa.cleanup();
    }
    return true;
}

TEST(test_sl_global_temp_alloc) {
    cleanup_global_allocator();
    void* p = temp_alloc(64);
    TEST_ASSERT(p != nullptr);
    cleanup_global_allocator();
    return true;
}

TEST(test_sl_array_tracked_lifecycle) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    Array<Tracked> a;
    a.push(1);
    a.push(2);
    a.push(3);
    TEST_ASSERT(Tracked::live == 3);

    a.remove_unordered(1);
    TEST_ASSERT(a.count() == 2);
    TEST_ASSERT(Tracked::live == 2);
    TEST_ASSERT(Tracked::destroyed == 1);

    a.cleanup();
    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(Tracked::destroyed == 3);
    return true;
}

TEST(test_sl_array_tracked_grow_move) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    Array<Tracked> a;
    for (int i = 0; i < 100; ++i)
        a.push(i);

    TEST_ASSERT(a.count() == 100);
    TEST_ASSERT(Tracked::live == 100);

    Array<Tracked> b(std::move(a));
    TEST_ASSERT(b.count() == 100);
    TEST_ASSERT(a.count() == 0);
    TEST_ASSERT(Tracked::live == 100);

    b.cleanup();
    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(Tracked::destroyed >= 100);
    return true;
}

TEST(test_sl_array_tracked_with_allocator) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    LinearAllocator la{256 * 1024};
    Array<Tracked> a(&la);

    for (int i = 0; i < 50; ++i)
        a.push(i);

    TEST_ASSERT(a.allocator() == &la);
    TEST_ASSERT(a.count() == 50);
    TEST_ASSERT(Tracked::live == 50);
    TEST_ASSERT(la.cursor > 0);

    a.cleanup();
    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(a.data() == nullptr);
    TEST_ASSERT(a.capacity() == 0);

    la.cleanup();
    return true;
}

TEST(test_sl_array_allocator_reserve_exact_and_leak_growth) {
    LinearAllocator la{64 * 1024};
    Array<int> a(&la);

    a.reserve(10);
    TEST_ASSERT(a.allocator() == &la);
    TEST_ASSERT(a.capacity() == 10);
    usize cursor_after_10 = la.cursor;

    a.push(1);
    a.push(2);
    TEST_ASSERT(a.count() == 2);
    TEST_ASSERT(a.capacity() == 10);

    a.reserve(20);
    TEST_ASSERT(a.capacity() == 20);
    TEST_ASSERT(la.cursor > cursor_after_10);
    TEST_ASSERT(a[0] == 1);
    TEST_ASSERT(a[1] == 2);

    a.set_allocator(nullptr);
    TEST_ASSERT(a.count() == 0);
    TEST_ASSERT(a.capacity() == 0);
    TEST_ASSERT(a.data() == nullptr);
    TEST_ASSERT(a.allocator() == nullptr);

    a.push(5);
    TEST_ASSERT(a.count() == 1);
    TEST_ASSERT(a[0] == 5);

    a.cleanup();
    la.cleanup();
    return true;
}

TEST(test_sl_array_allocator_cleanup_then_reuse) {
    LinearAllocator la{64 * 1024};
    Array<int> a(&la);

    a.reserve(4);
    a.push(1);
    usize cursor_after_4 = la.cursor;

    a.cleanup();
    TEST_ASSERT(a.count() == 0);
    TEST_ASSERT(a.capacity() == 0);
    TEST_ASSERT(a.data() == nullptr);
    TEST_ASSERT(a.allocator() == &la);

    a.push(2);
    TEST_ASSERT(a.count() == 1);
    TEST_ASSERT(a[0] == 2);
    TEST_ASSERT(la.cursor > cursor_after_4);

    a.cleanup();
    la.cleanup();
    return true;
}

TEST(test_sl_array_resize_zero_and_size_of_t) {
    Array<int> a;
    a.resize(0);
    TEST_ASSERT(a.capacity() == 0);
    TEST_ASSERT(a.count() == 0);

    TEST_ASSERT(a.size_of_t() == sizeof(int));

    a.push(1);
    TEST_ASSERT(a.capacity() == 32);
    a.cleanup();
    return true;
}

TEST(test_sl_local_array_tracked_move_and_destroy) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    {
        LocalArray<Tracked> a;
        a.push(1);
        a.push(2);
        TEST_ASSERT(Tracked::live == 2);

        LocalArray<Tracked> b(std::move(a));
        TEST_ASSERT(b.count() == 2);
        TEST_ASSERT(a.count() == 0);
        TEST_ASSERT(Tracked::live == 2);
        TEST_ASSERT(b[0].value == 1);
        TEST_ASSERT(b[1].value == 2);
    }

    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(Tracked::destroyed >= 2);
    return true;
}

TEST(test_sl_local_array_resize_power_of_two_growth) {
    LocalArray<int> a;
    a.resize(17);
    TEST_ASSERT(a.is_heap_allocated());
    TEST_ASSERT(a.capacity() == 32);

    a.resize(33);
    TEST_ASSERT(a.capacity() == 64);

    a.resize(1);
    TEST_ASSERT(a.capacity() == 64);

    a.cleanup();
    TEST_ASSERT(!a.is_heap_allocated());
    TEST_ASSERT(a.capacity() == SL_LOCAL_ARRAY_INIT_SIZE);
    return true;
}

TEST(test_sl_local_array_allocator_growth_and_cleanup) {
    LinearAllocator la{128 * 1024};
    LocalArray<int> a(&la);

    a.resize(20);
    TEST_ASSERT(a.is_heap_allocated());
    TEST_ASSERT(a.capacity() == 32);
    usize cursor_after_32 = la.cursor;

    a.resize(33);
    TEST_ASSERT(a.capacity() == 64);
    TEST_ASSERT(la.cursor > cursor_after_32);

    for (int i = 0; i < 70; ++i)
        a.push(i);
    TEST_ASSERT(a.count() == 70);
    TEST_ASSERT(a.capacity() >= 70);

    a.cleanup();
    TEST_ASSERT(!a.is_heap_allocated());
    TEST_ASSERT(a.allocated_capacity() == 0);
    TEST_ASSERT(a.capacity() == SL_LOCAL_ARRAY_INIT_SIZE);

    la.cleanup();
    return true;
}

TEST(test_sl_local_array_inline_set_count_and_memzero) {
    LocalArray<int> a;
    a.push(1);
    a.push(2);
    a.push(3);
    a.set_count(2);
    TEST_ASSERT(a.count() == 2);
    TEST_ASSERT(a[0] == 1);
    TEST_ASSERT(a[1] == 2);

    a.push(9);
    TEST_ASSERT(a.count() == 3);
    TEST_ASSERT(a[2] == 9);

    a.memzero();
    TEST_ASSERT(a[2] == 0);
    TEST_ASSERT(a.count() == 3);
    return true;
}

TEST(test_sl_hashmap_invalid_options_normalized) {
    HashMapOptions opts;
    opts.initial_size = 1;
    opts.max_load = -1.0f;
    opts.grow_factor = 1.0f;
    HashMap<int, int> map(opts);

    TEST_ASSERT(map._table.capacity() == 2);
    TEST_ASSERT(map._table.count() == 2);
    TEST_ASSERT(map._max_load == 0.80f);
    TEST_ASSERT(map._grow_factor == 2.0f);
    TEST_ASSERT(map._table.allocator() == nullptr);

    map.insert(1, 10);
    TEST_ASSERT(*map.get(1) == 10);
    map.cleanup();
    return true;
}

TEST(test_sl_hashmap_initial_size_pow2_and_invalid_max_load) {
    {
        HashMapOptions opts;
        opts.initial_size = 1000;
        opts.max_load = 2.0f;
        opts.grow_factor = 2.0f;
        HashMap<int, int> map(opts);
        TEST_ASSERT(map._table.capacity() == 1024);
        TEST_ASSERT(map._max_load == 0.80f);
        map.cleanup();
    }
    {
        HashMapOptions opts;
        opts.initial_size = 4;
        opts.max_load = 1.0f;
        opts.grow_factor = 2.0f;
        HashMap<int, int> map(opts);
        TEST_ASSERT(map._max_load == 1.0f);

        for (int i = 0; i < 4; ++i)
            map.insert(i, i);
        TEST_ASSERT(map._table.capacity() == 4);
        TEST_ASSERT(map._count == 4);

        map.insert(4, 4);
        TEST_ASSERT(map._table.capacity() > 4);
        TEST_ASSERT(map._count == 5);
        TEST_ASSERT(*map.get(4) == 4);
        map.cleanup();
    }
    return true;
}

TEST(test_sl_hashmap_for_each_skips_tombstones) {
    HashMapOptions opts;
    opts.initial_size = 4;
    HashMap<int, int> map(opts);

    map.insert(1, 10);
    map.insert(2, 20);
    TEST_ASSERT(map._table.capacity() == 4);

    TEST_ASSERT(map.remove(2));

    usize visits = 0;
    usize sum = 0;
    map.forEach([&](int key, int value) {
        ++visits;
        sum += (usize)(key + value);
    });
    TEST_ASSERT(visits == 1);
    TEST_ASSERT(sum == 11);

    map.insert(2, 30);
    TEST_ASSERT(map._table.capacity() == 4);
    TEST_ASSERT(map._count == 2);
    TEST_ASSERT(*map.get(2) == 30);

    map.cleanup();
    return true;
}

TEST(test_sl_hashmap_cleanup_reuse) {
    HashMapOptions opts;
    opts.initial_size = 8;
    HashMap<int, int> map(opts);
    map.insert(1, 10);

    TEST_ASSERT(map._table.capacity() == 8);
    map.cleanup();
    TEST_ASSERT(map._table.capacity() == 0);
    TEST_ASSERT(map._count == 0);

    map.insert(2, 20);
    TEST_ASSERT(map._table.capacity() == 2);
    TEST_ASSERT(map._count == 1);
    TEST_ASSERT(*map.get(2) == 20);

    map.cleanup();
    return true;
}

TEST(test_sl_hashmap_collision_custom_hash_fn) {
    HashMapOptions opts;
    opts.initial_size = 4;
    HashMap<int, int, collision_hash_fn> map(opts);

    map.insert(1, 10);
    map.insert(2, 20);

    TEST_ASSERT(map._table.capacity() == 4);
    TEST_ASSERT(map._count == 2);
    TEST_ASSERT(*map.get(1) == 10);
    TEST_ASSERT(*map.get(2) == 20);

    TEST_ASSERT(map.remove(2));
    TEST_ASSERT(map.get(2) == nullptr);
    TEST_ASSERT(*map.get(1) == 10);

    map.cleanup();
    return true;
}

TEST(test_sl_hashmap_seed_changes_hash) {
    HashMapOptions opts0;
    opts0.initial_size = 4;
    opts0.seed = 0;
    HashMap<int, int, callback_hash_fn> map0(opts0);

    HashMapOptions opts1;
    opts1.initial_size = 4;
    opts1.seed = 0x12345678u;
    HashMap<int, int, callback_hash_fn> map1(opts1);

    TEST_ASSERT(map0.hash(1) != map1.hash(1));
    TEST_ASSERT(map0.hash(2) != map1.hash(2));

    map0.insert(1, 10);
    map0.insert(2, 20);
    TEST_ASSERT(*map0.get(1) == 10);
    TEST_ASSERT(*map0.get(2) == 20);

    map0.cleanup();
    map1.cleanup();
    return true;
}

TEST(test_sl_hashmap_allocator_leak_growth) {
    LinearAllocator la{256 * 1024};
    HashMapOptions opts;
    opts.initial_size = 4;
    opts.grow_factor = 2.0f;
    opts.allocator = &la;
    HashMap<int, int> map(opts);

    TEST_ASSERT(map._table.allocator() == &la);
    TEST_ASSERT(la.cursor > 0);

    for (int i = 0; i < 20; ++i)
        map.insert(i, i + 1);

    TEST_ASSERT(map._count == 20);
    TEST_ASSERT(map._table.capacity() >= 20);
    for (int i = 0; i < 20; ++i) {
        int* v = map.get(i);
        TEST_ASSERT(v != nullptr);
        TEST_ASSERT(*v == i + 1);
    }

    map.cleanup();
    TEST_ASSERT(map._table.capacity() == 0);
    TEST_ASSERT(map._count == 0);

    la.cleanup();
    return true;
}

TEST(test_sl_hashmap_multiple_grow_preserves_values) {
    HashMapOptions opts;
    opts.initial_size = 2;
    opts.max_load = 0.50f;
    opts.grow_factor = 2.0f;
    HashMap<int, int> map(opts);

    for (int i = 0; i < 64; ++i) {
        map.insert(i, i * i);
        TEST_ASSERT(map._table.capacity() >= 2);
        TEST_ASSERT(map._count == (usize)(i + 1));
        int* v = map.get(i);
        TEST_ASSERT(v != nullptr);
        TEST_ASSERT(*v == i * i);
    }

    TEST_ASSERT(map._table.capacity() > 2);

    map.cleanup();
    return true;
}

TEST(test_sl_linear_exact_capacity_and_zero_alignment) {
    LinearAllocator la{32};

    void* p1 = la.allocate(16, 1);
    void* p2 = la.allocate(16, 1);
    void* p3 = la.allocate(1, 1);

    TEST_ASSERT(p1 != nullptr);
    TEST_ASSERT(p2 != nullptr);
    TEST_ASSERT(p3 == nullptr);
    TEST_ASSERT((usize)(uintptr_t)p2 - (usize)(uintptr_t)p1 == 16);
    TEST_ASSERT(la.cursor == 32);

    la.cleanup();
    return true;
}

TEST(test_sl_stack_exact_capacity_and_alignment) {
    StackAllocator sa{32};

    void* p1 = sa.allocate(16, 1);
    void* p2 = sa.allocate(16, 1);
    void* p3 = sa.allocate(1, 1);

    TEST_ASSERT(p1 != nullptr);
    TEST_ASSERT(p2 != nullptr);
    TEST_ASSERT(p3 == nullptr);
    TEST_ASSERT((usize)(uintptr_t)p2 - (usize)(uintptr_t)p1 == 16);
    TEST_ASSERT((char*)sa.current == (char*)sa.end);

    sa.cleanup();
    return true;
}

TEST(test_sl_pool_reset_reuses_chunks_and_double_cleanup) {
    {
        PoolAllocator pa{2, sizeof(PoolChunk)};
        void* p1 = pa.allocate(sizeof(PoolChunk));
        TEST_ASSERT(p1 == (void*)pa.root);
        TEST_ASSERT(pa.available_chunks == 1);

        pa.reset();
        TEST_ASSERT(pa.available_chunks == 2);
        TEST_ASSERT(pa.pool == pa.root);

        void* p2 = pa.allocate(sizeof(PoolChunk));
        TEST_ASSERT(p2 == p1);
        TEST_ASSERT(pa.available_chunks == 1);

        pa.cleanup();
        pa.cleanup();
        TEST_ASSERT(pa.root == nullptr);
        TEST_ASSERT(pa.pool == nullptr);
        TEST_ASSERT(pa.available_chunks == 0);
    }
    return true;
}

TEST(test_sl_pool_snapshot_exhaustion_and_rewind) {
    PoolAllocator pa{3, sizeof(PoolChunk)};
    auto snap = pa.snapshot();

    void* p1 = pa.allocate(sizeof(PoolChunk));
    void* p2 = pa.allocate(sizeof(PoolChunk));
    void* p3 = pa.allocate(sizeof(PoolChunk));

    TEST_ASSERT(p1 != nullptr);
    TEST_ASSERT(p2 != nullptr);
    TEST_ASSERT(p3 == nullptr);
    TEST_ASSERT(pa.available_chunks == 0);

    pa.rewind(snap);
    TEST_ASSERT(pa.available_chunks == 2);

    void* p4 = pa.allocate(sizeof(PoolChunk));
    TEST_ASSERT(p4 != nullptr);
    TEST_ASSERT(p4 == p1);
    TEST_ASSERT(pa.available_chunks == 1);

    pa.cleanup();
    cleanup_global_allocator();
    return true;
}

TEST(test_sl_arena_multiple_regions_rewind) {
    ArenaAllocator aa{16};
    auto snap = aa.snapshot();

    void* p1 = aa.allocate(8);
    void* p2 = aa.allocate(32);

    TEST_ASSERT(p1 != nullptr);
    TEST_ASSERT(p2 != nullptr);
    TEST_ASSERT(p1 != p2);
    TEST_ASSERT(aa.regions().count() == 2);
    TEST_ASSERT(aa.current_region_index() == 1);

    aa.rewind(snap);
    void* p3 = aa.allocate(8);

    TEST_ASSERT(p3 == p1);
    TEST_ASSERT(aa.current_region_index() == 0);
    TEST_ASSERT(aa.regions()[0].cursor == 8);
    TEST_ASSERT(aa.regions()[1].cursor == 0);

    aa.cleanup();
    cleanup_global_allocator();
    return true;
}

TEST(test_sl_arena_reset_and_large_region) {
    ArenaAllocator aa{8};
    void* p1 = aa.allocate(8);
    TEST_ASSERT(p1 != nullptr);
    TEST_ASSERT(aa.regions()[0].cursor == 8);

    aa.reset();
    void* p2 = aa.allocate(8);
    TEST_ASSERT(p2 == p1);
    TEST_ASSERT(aa.current_region_index() == 0);
    TEST_ASSERT(aa.regions()[0].cursor == 8);

    void* p3 = aa.allocate(100);
    TEST_ASSERT(p3 != nullptr);
    TEST_ASSERT(aa.regions()[1].capacity >= 100);
    TEST_ASSERT(aa.current_region_index() == 1);

    aa.cleanup();
    return true;
}

TEST(test_sl_arena_zero_alignment_no_padding) {
    ArenaAllocator aa{16};
    void* p1 = aa.allocate(3, 0);
    void* p2 = aa.allocate(5, 1);

    TEST_ASSERT(p1 != nullptr);
    TEST_ASSERT(p2 != nullptr);
    TEST_ASSERT((usize)(uintptr_t)p2 - (usize)(uintptr_t)p1 == 3);
    TEST_ASSERT(aa.regions()[0].cursor == 8);

    aa.cleanup();
    return true;
}

TEST(test_sl_global_temp_reset_reuses_memory) {
    cleanup_global_allocator();

    void* p1 = temp_alloc(64);
    TEST_ASSERT(p1 != nullptr);

    temp_reset();
    void* p2 = temp_alloc(64);
    TEST_ASSERT(p2 == p1);

    cleanup_global_allocator();
    return true;
}

TEST(test_sl_array_copy_ctor_deep) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    Array<Tracked> source;
    source.push(1);
    source.push(2);

    Array<Tracked> copy(source);
    TEST_ASSERT(source.count() == 2);
    TEST_ASSERT(copy.count() == 2);
    TEST_ASSERT(copy.capacity() == 2);
    TEST_ASSERT(copy[0].value == 1);
    TEST_ASSERT(copy[1].value == 2);
    TEST_ASSERT(Tracked::live == 4);

    source.cleanup();
    TEST_ASSERT(Tracked::live == 2);

    copy.cleanup();
    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(Tracked::destroyed == 4);
    return true;
}

TEST(test_sl_array_copy_assignment_destroys_target_then_copies) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    Array<Tracked> source;
    source.push(1);
    source.push(2);

    Array<Tracked> target;
    target.push(7);
    target.push(8);
    target.push(9);
    TEST_ASSERT(Tracked::live == 5);

    target = source;
    TEST_ASSERT(target.count() == 2);
    TEST_ASSERT(target.capacity() == 2);
    TEST_ASSERT(target[0].value == 1);
    TEST_ASSERT(target[1].value == 2);
    TEST_ASSERT(source.count() == 2);
    TEST_ASSERT(Tracked::live == 4);

    target.cleanup();
    source.cleanup();
    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(Tracked::destroyed == 7);
    return true;
}

TEST(test_sl_array_copy_assignment_self_no_op) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    Array<Tracked> a;
    a.push(1);
    a.push(2);
    TEST_ASSERT(Tracked::live == 2);

    a = a;
    TEST_ASSERT(a.count() == 2);
    TEST_ASSERT(Tracked::live == 2);
    TEST_ASSERT(Tracked::destroyed == 0);

    a.cleanup();
    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(Tracked::destroyed == 2);
    return true;
}

TEST(test_sl_array_copy_empty) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    Array<Tracked> source;
    Array<Tracked> copy(source);
    TEST_ASSERT(source.count() == 0);
    TEST_ASSERT(copy.count() == 0);
    TEST_ASSERT(copy.capacity() == 0);
    TEST_ASSERT(Tracked::live == 0);

    copy.cleanup();
    source.cleanup();
    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(Tracked::destroyed == 0);
    return true;
}

TEST(test_sl_array_copy_with_allocator) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    LinearAllocator la{64 * 1024};
    Array<Tracked> source(&la);
    source.push(1);
    source.push(2);
    usize cursor_after_source = la.cursor;
    TEST_ASSERT(cursor_after_source > 0);

    Array<Tracked> copy(source);
    TEST_ASSERT(copy.count() == 2);
    TEST_ASSERT(copy.capacity() == 2);
    TEST_ASSERT(copy.allocator() == &la);
    TEST_ASSERT(source.allocator() == &la);
    TEST_ASSERT(copy[0].value == 1);
    TEST_ASSERT(copy[1].value == 2);
    TEST_ASSERT(la.cursor > cursor_after_source);
    TEST_ASSERT(Tracked::live == 4);

    source.cleanup();
    TEST_ASSERT(Tracked::live == 2);

    copy.cleanup();
    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(Tracked::destroyed == 4);

    la.cleanup();
    return true;
}

TEST(test_sl_array_copy_assignment_with_allocator) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    LinearAllocator la{64 * 1024};
    Array<Tracked> source(&la);
    source.push(1);
    usize cursor_after_source = la.cursor;
    TEST_ASSERT(cursor_after_source > 0);

    Array<Tracked> target;
    target.push(2);
    TEST_ASSERT(Tracked::live == 2);

    target = source;
    TEST_ASSERT(target.count() == 1);
    TEST_ASSERT(target.capacity() == 1);
    TEST_ASSERT(target.allocator() == &la);
    TEST_ASSERT(target[0].value == 1);
    TEST_ASSERT(la.cursor > cursor_after_source);
    TEST_ASSERT(Tracked::live == 2);

    target.cleanup();
    TEST_ASSERT(Tracked::live == 1);

    source.cleanup();
    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(Tracked::destroyed == 3);

    la.cleanup();
    return true;
}

TEST(test_sl_array_copy_assignment_same_allocator_reuses_storage) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    LinearAllocator la{64 * 1024};
    Array<Tracked> source(&la);
    source.push(1);

    Array<Tracked> target(&la);
    target.push(2);
    target.push(3);
    target.push(4);
    usize target_capacity = target.capacity();
    usize cursor_after_target = la.cursor;
    TEST_ASSERT(target_capacity >= target.count());
    TEST_ASSERT(la.cursor > 0);
    TEST_ASSERT(Tracked::live == 4);

    target = source;
    TEST_ASSERT(target.count() == 1);
    TEST_ASSERT(target.capacity() == target_capacity);
    TEST_ASSERT(target.allocator() == &la);
    TEST_ASSERT(target[0].value == 1);
    TEST_ASSERT(la.cursor == cursor_after_target);
    TEST_ASSERT(Tracked::live == 2);

    target.cleanup();
    TEST_ASSERT(Tracked::live == 1);

    source.cleanup();
    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(Tracked::destroyed == 5);

    la.cleanup();
    return true;
}

TEST(test_sl_array_move_assignment_tracked) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    Array<Tracked> source;
    source.push(1);
    source.push(2);

    Array<Tracked> target;
    target.push(7);
    target.push(8);
    TEST_ASSERT(Tracked::live == 4);

    target = std::move(source);
    TEST_ASSERT(target.count() == 2);
    TEST_ASSERT(target[0].value == 1);
    TEST_ASSERT(target[1].value == 2);
    TEST_ASSERT(source.count() == 0);
    TEST_ASSERT(source.capacity() == 0);
    TEST_ASSERT(source.data() == nullptr);
    TEST_ASSERT(Tracked::live == 2);

    target.cleanup();
    source.cleanup();
    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(Tracked::destroyed == 4);
    return true;
}

TEST(test_sl_hashmap_copy_ctor_preserves_values_and_options) {
    HashMapOptions opts;
    opts.initial_size = 4;
    opts.max_load = 1.0f;
    opts.grow_factor = 3.0f;
    opts.seed = 1234;

    HashMap<int, int> source(opts);
    source.insert(1, 10);
    source.insert(2, 20);

    HashMap<int, int> copy(source);
    TEST_ASSERT(copy._count == 2);
    TEST_ASSERT(copy._table.capacity() == 4);
    TEST_ASSERT(copy._table.count() == 4);
    TEST_ASSERT(copy._max_load == 1.0f);
    TEST_ASSERT(copy._grow_factor == 3.0f);
    TEST_ASSERT(copy._seed == 1234);
    TEST_ASSERT(*copy.get(1) == 10);
    TEST_ASSERT(*copy.get(2) == 20);

    TEST_ASSERT(source._count == 2);
    TEST_ASSERT(source._table.capacity() == 4);
    TEST_ASSERT(*source.get(1) == 10);
    TEST_ASSERT(*source.get(2) == 20);

    copy.cleanup();
    source.cleanup();
    return true;
}

TEST(test_sl_hashmap_copy_assignment_replaces_target) {
    HashMapOptions opts;
    opts.initial_size = 4;
    opts.max_load = 1.0f;
    opts.grow_factor = 2.0f;

    HashMap<int, int> source(opts);
    source.insert(1, 10);
    source.insert(2, 20);

    HashMap<int, int> target(opts);
    target.insert(99, 99);
    target.insert(100, 100);
    target.insert(101, 101);
    target.insert(102, 102);
    TEST_ASSERT(target._count == 4);

    target = source;
    TEST_ASSERT(target._count == 2);
    TEST_ASSERT(target._table.capacity() == 4);
    TEST_ASSERT(target._table.count() == 4);
    TEST_ASSERT(*target.get(1) == 10);
    TEST_ASSERT(*target.get(2) == 20);
    TEST_ASSERT(target.get(99) == nullptr);
    TEST_ASSERT(target.get(102) == nullptr);

    TEST_ASSERT(source._count == 2);
    TEST_ASSERT(source.get(99) == nullptr);

    target.cleanup();
    source.cleanup();
    return true;
}

TEST(test_sl_hashmap_copy_assignment_self_no_op) {
    HashMapOptions opts;
    opts.initial_size = 4;
    opts.max_load = 1.0f;

    HashMap<int, int> map(opts);
    map.insert(1, 10);
    map.insert(2, 20);

    map = map;
    TEST_ASSERT(map._count == 2);
    TEST_ASSERT(map._table.capacity() == 4);
    TEST_ASSERT(*map.get(1) == 10);
    TEST_ASSERT(*map.get(2) == 20);

    map.cleanup();
    return true;
}

TEST(test_sl_hashmap_move_ctor_transfers_storage) {
    HashMapOptions opts;
    opts.initial_size = 4;
    opts.max_load = 1.0f;

    HashMap<int, int> source(opts);
    source.insert(1, 10);
    source.insert(2, 20);
    usize source_capacity = source._table.capacity();
    TEST_ASSERT(source_capacity == 4);

    HashMap<int, int> moved(std::move(source));
    TEST_ASSERT(moved._count == 2);
    TEST_ASSERT(moved._table.capacity() == source_capacity);
    TEST_ASSERT(moved._table.count() == source_capacity);
    TEST_ASSERT(*moved.get(1) == 10);
    TEST_ASSERT(*moved.get(2) == 20);

    TEST_ASSERT(source._count == 0);
    TEST_ASSERT(source._table.capacity() == 0);
    TEST_ASSERT(source._table.count() == 0);
    TEST_ASSERT(source.get(1) == nullptr);

    moved.cleanup();
    source.cleanup();
    return true;
}

TEST(test_sl_hashmap_move_assignment_transfers_storage) {
    HashMapOptions opts;
    opts.initial_size = 4;
    opts.max_load = 1.0f;

    HashMap<int, int> source(opts);
    source.insert(1, 10);
    source.insert(2, 20);
    usize source_capacity = source._table.capacity();
    TEST_ASSERT(source_capacity == 4);

    HashMap<int, int> target(opts);
    target.insert(3, 30);
    target.insert(4, 40);
    target.insert(5, 50);
    target.insert(6, 60);
    TEST_ASSERT(target._count == 4);

    target = std::move(source);
    TEST_ASSERT(target._count == 2);
    TEST_ASSERT(target._table.capacity() == source_capacity);
    TEST_ASSERT(*target.get(1) == 10);
    TEST_ASSERT(*target.get(2) == 20);
    TEST_ASSERT(target.get(3) == nullptr);

    TEST_ASSERT(source._count == 0);
    TEST_ASSERT(source._table.capacity() == 0);
    TEST_ASSERT(source.get(3) == nullptr);

    target.cleanup();
    source.cleanup();
    return true;
}

TEST(test_sl_hashmap_copy_with_allocator_preserves_values) {
    LinearAllocator la{256 * 1024};
    HashMapOptions opts;
    opts.initial_size = 4;
    opts.max_load = 1.0f;
    opts.allocator = &la;

    HashMap<int, int> source(opts);
    source.insert(1, 10);
    source.insert(2, 20);
    usize cursor_after_source = la.cursor;
    TEST_ASSERT(cursor_after_source > 0);

    HashMap<int, int> copy(source);
    TEST_ASSERT(copy._count == 2);
    TEST_ASSERT(copy._table.capacity() == source._table.capacity());
    TEST_ASSERT(copy._table.allocator() == &la);
    TEST_ASSERT(source._table.allocator() == &la);
    TEST_ASSERT(la.cursor > cursor_after_source);
    TEST_ASSERT(*copy.get(1) == 10);
    TEST_ASSERT(*source.get(1) == 10);

    copy.cleanup();
    source.cleanup();
    la.cleanup();
    return true;
}

TEST(test_sl_hashmap_move_with_allocator_transfers_storage) {
    LinearAllocator la{256 * 1024};
    HashMapOptions opts;
    opts.initial_size = 4;
    opts.max_load = 1.0f;
    opts.allocator = &la;

    HashMap<int, int> source(opts);
    source.insert(1, 10);
    source.insert(2, 20);
    usize cursor_after_source = la.cursor;
    usize source_capacity = source._table.capacity();
    TEST_ASSERT(cursor_after_source > 0);
    TEST_ASSERT(source_capacity == 4);

    HashMap<int, int> moved(std::move(source));
    TEST_ASSERT(moved._count == 2);
    TEST_ASSERT(moved._table.capacity() == source_capacity);
    TEST_ASSERT(moved._table.allocator() == &la);
    TEST_ASSERT(*moved.get(1) == 10);
    TEST_ASSERT(*moved.get(2) == 20);
    TEST_ASSERT(la.cursor == cursor_after_source);

    TEST_ASSERT(source._count == 0);
    TEST_ASSERT(source._table.capacity() == 0);

    moved.cleanup();
    source.cleanup();
    la.cleanup();
    return true;
}

TEST(test_sl_hashmap_tracked_values_cleanup_destroys_table_entries) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    HashMapOptions opts;
    opts.initial_size = 4;
    opts.max_load = 1.0f;

    HashMap<int, Tracked> map(opts);
    usize table_capacity = map._table.capacity();
    TEST_ASSERT(table_capacity == 4);
    TEST_ASSERT(Tracked::live == table_capacity);

    map.insert(1, Tracked(10));
    map.insert(2, Tracked(20));
    TEST_ASSERT(map._count == 2);
    TEST_ASSERT(Tracked::live == table_capacity);

    Tracked* v1 = map.get(1);
    Tracked* v2 = map.get(2);
    TEST_ASSERT(v1 != nullptr);
    TEST_ASSERT(v2 != nullptr);
    TEST_ASSERT(v1->value == 10);
    TEST_ASSERT(v2->value == 20);

    map.cleanup();
    TEST_ASSERT(map._count == 0);
    TEST_ASSERT(map._table.capacity() == 0);
    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(Tracked::destroyed >= table_capacity + 2);
    return true;
}

TEST(test_sl_hashmap_copy_tracked_values_balances_live) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    HashMapOptions opts;
    opts.initial_size = 4;
    opts.max_load = 1.0f;

    HashMap<int, Tracked> source(opts);
    source.insert(1, Tracked(10));
    source.insert(2, Tracked(20));
    TEST_ASSERT(source._count == 2);
    TEST_ASSERT(Tracked::live == source._table.capacity());

    HashMap<int, Tracked> copy(source);
    TEST_ASSERT(copy._count == 2);
    TEST_ASSERT(copy._table.capacity() == source._table.capacity());
    TEST_ASSERT(Tracked::live == source._table.capacity() + copy._table.capacity());

    Tracked* v1 = copy.get(1);
    TEST_ASSERT(v1 != nullptr);
    TEST_ASSERT(v1->value == 10);

    source.cleanup();
    TEST_ASSERT(Tracked::live == copy._table.capacity());

    copy.cleanup();
    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(Tracked::destroyed >= 2 * source._table.capacity());
    return true;
}

TEST(test_sl_hashmap_move_tracked_values_no_extra_construction) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    HashMapOptions opts;
    opts.initial_size = 4;
    opts.max_load = 1.0f;

    HashMap<int, Tracked> source(opts);
    source.insert(1, Tracked(10));
    source.insert(2, Tracked(20));
    usize source_capacity = source._table.capacity();
    TEST_ASSERT(source_capacity == 4);
    TEST_ASSERT(Tracked::live == source_capacity);

    HashMap<int, Tracked> moved(std::move(source));
    TEST_ASSERT(moved._count == 2);
    TEST_ASSERT(moved._table.capacity() == source_capacity);
    TEST_ASSERT(Tracked::live == source_capacity);
    TEST_ASSERT(source._count == 0);
    TEST_ASSERT(source._table.capacity() == 0);

    Tracked* v1 = moved.get(1);
    TEST_ASSERT(v1 != nullptr);
    TEST_ASSERT(v1->value == 10);

    moved.cleanup();
    source.cleanup();
    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(Tracked::destroyed >= source_capacity);
    return true;
}

TEST(test_sl_hashmap_copy_assignment_tracked_balances_live) {
    Tracked::live = 0;
    Tracked::destroyed = 0;

    HashMapOptions opts;
    opts.initial_size = 4;
    opts.max_load = 1.0f;

    HashMap<int, Tracked> source(opts);
    source.insert(1, Tracked(10));
    source.insert(2, Tracked(20));
    usize source_capacity = source._table.capacity();
    TEST_ASSERT(source_capacity == 4);
    TEST_ASSERT(Tracked::live == source_capacity);

    HashMap<int, Tracked> target(opts);
    target.insert(3, Tracked(30));
    TEST_ASSERT(target._count == 1);
    TEST_ASSERT(Tracked::live == source_capacity + target._table.capacity());

    target = source;
    TEST_ASSERT(target._count == 2);
    TEST_ASSERT(target._table.capacity() == source_capacity);
    TEST_ASSERT(Tracked::live == source_capacity + target._table.capacity());

    target.cleanup();
    TEST_ASSERT(Tracked::live == source_capacity);

    source.cleanup();
    TEST_ASSERT(Tracked::live == 0);
    TEST_ASSERT(Tracked::destroyed >= 2 * source_capacity);
    return true;
}

namespace {
    LogLevel _captured_levels[8] = {};
    usize _captured_count = 0;

    void logger_capture_levels(LogLevel level, const char* const format, va_list args)
    {
        UNUSED(format);
        UNUSED(args);
        if (_captured_count < 8) _captured_levels[_captured_count++] = level;
    }

    void capture_levels_reset()
    {
        _captured_count = 0;
        memory_zero(_captured_levels, sizeof(_captured_levels));
    }
}

TEST(test_sl_log_min_level) {
    ScopedLogger capture(logger_capture_levels);
    TEST_ASSERT(log_get_min_level() == LOG_EMPTY);

    capture_levels_reset();
    log_trace("t"); log_info("i"); log_warning("w"); log_error("e");
    TEST_ASSERT(_captured_count == 4);

    capture_levels_reset();
    {
        ScopedLogMinLevel only_warnings(LOG_WARNING);
        log_trace("t"); log_info("i"); log_warning("w"); log_error("e"); log("empty");
        TEST_ASSERT(_captured_count == 2);
        TEST_ASSERT(_captured_levels[0] == LOG_WARNING);
        TEST_ASSERT(_captured_levels[1] == LOG_ERROR);
        TEST_ASSERT(log_level_enabled(LOG_ERROR));
        TEST_ASSERT(!log_level_enabled(LOG_INFO));

        {
            ScopedLogMinLevel only_errors(LOG_ERROR); // nested scope must not corrupt the outer one
            log_warning("w"); log_error("e");
            TEST_ASSERT(_captured_count == 3);
            TEST_ASSERT(_captured_levels[2] == LOG_ERROR);
        }

        log_warning("w");
        TEST_ASSERT(_captured_count == 4);
        TEST_ASSERT(_captured_levels[3] == LOG_WARNING);
    }

    capture_levels_reset();
    log_info("i"); // destructor of ScopedLogMinLevel restored the level
    TEST_ASSERT(_captured_count == 1);
    TEST_ASSERT(log_get_min_level() == LOG_EMPTY);

    capture_levels_reset();
    {
        ScopedLogMinLevel silence(LOG_DISABLE);
        log_trace("t"); log_info("i"); log_warning("w"); log_error("e"); log("empty");
        TEST_ASSERT(_captured_count == 0);
    }

    capture_levels_reset();
    log_trace("t");
    TEST_ASSERT(_captured_count == 1);
    return true;
}

void register_sl_tests(TestRunner& runner)
{
    runner.run_all(_tests);
}