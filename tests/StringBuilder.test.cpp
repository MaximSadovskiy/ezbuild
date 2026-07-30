#include "../Sl.hpp"
#include "Test.hpp"

using namespace Sl;

namespace { TestCase* _tests = nullptr; }

TEST(test_sb_append_basic) {
    StrBuilder builder;
    builder.append("hello", 5);
    TEST_ASSERT(builder.count() == 5);
    TEST_ASSERT(memory_equals(builder.data(), 5, "hello", 5));
    builder.cleanup();
    return true;
}

TEST(test_sb_append_multiple) {
    StrBuilder builder;
    builder.append("hello", 5);
    builder.append(" world", 6);
    TEST_ASSERT(builder.count() == 11);
    TEST_ASSERT(memory_equals(builder.data(), 11, "hello world", 11));
    builder.cleanup();
    return true;
}

TEST(test_sb_append_cstr) {
    StrBuilder builder;
    builder.append("test string");
    TEST_ASSERT(builder.count() == 11);
    TEST_ASSERT(memory_equals(builder.data(), 11, "test string", 11));
    builder.cleanup();
    return true;
}

TEST(test_sb_append_strview) {
    StrBuilder builder;
    StrView sv{"hello", 5};
    builder.append(sv);
    TEST_ASSERT(builder.count() == 5);
    builder.cleanup();
    return true;
}

TEST(test_sb_reset) {
    StrBuilder builder;
    builder.append("initial", 7);
    TEST_ASSERT(builder.count() == 7);
    builder.reset();
    TEST_ASSERT(builder.count() == 0);
    builder.cleanup();
    return true;
}

TEST(test_sb_appendf) {
    StrBuilder builder;
    builder.appendf("Value: %d, name: %s", 42, "test");
    TEST_ASSERT(builder.count() == 21);
    TEST_ASSERT(memory_equals(builder.data(), 21, "Value: 42, name: test", 21));
    builder.cleanup();
    return true;
}

TEST(test_sb_to_string_view) {
    StrBuilder builder;
    builder.append("hello world");
    StrView sv = builder.to_string_view();
    TEST_ASSERT(sv.size == 11);
    TEST_ASSERT(memory_equals(sv.data, 11, "hello world", 11));
    builder.cleanup();
    return true;
}

TEST(test_sb_align) {
    StrBuilder builder;
    builder.append("abc", 3);
    builder.align(4);
    TEST_ASSERT(builder.count() == 4);
    TEST_ASSERT(builder.data()[3] == 0);
    builder.cleanup();
    return true;
}

TEST(test_sb_capacity_growth) {
    StrBuilder builder;
    builder.reserve(5);
    TEST_ASSERT(builder.capacity() == 5);
    TEST_ASSERT(builder.data() != nullptr);
    builder.append("1234567890", 10);
    TEST_ASSERT(builder.count() == 10);
    TEST_ASSERT(builder.capacity() >= 10);
    builder.cleanup();
    return true;
}

TEST(test_sb_empty_string) {
    StrBuilder builder;
    builder.append("", 0);
    TEST_ASSERT(builder.count() == 0);
    builder.cleanup();
    return true;
}

TEST(test_sb_append_null) {
    StrBuilder builder;
    for (int i = 0; i < 5; ++i)
        builder.append_null();
    TEST_ASSERT(builder.count() == 5);
    TEST_ASSERT(builder.data()[0] == 0);
    TEST_ASSERT(builder.data()[4] == 0);
    builder.clear();
    for (int i = 0; i < 5; ++i)
        builder.append_null(false);
    TEST_ASSERT(builder.count() == 0);
    builder.cleanup();
    return true;
}

TEST(test_sb_cleanup) {
    StrBuilder builder;
    builder.append("test", 4);
    builder.cleanup();
    TEST_ASSERT(builder.data() == nullptr);
    TEST_ASSERT(builder.count() == 0);
    TEST_ASSERT(builder.capacity() == 0);
    return true;
}

TEST(test_sb_double_cleanup) {
    StrBuilder builder;
    builder.reserve(10);
    builder.cleanup();
    builder.cleanup();
    TEST_ASSERT(builder.data() == nullptr);
    TEST_ASSERT(builder.count() == 0);
    TEST_ASSERT(builder.capacity() == 0);
    return true;
}

TEST(test_sb_appendf_null_format) {
    StrBuilder builder;
    builder.appendf(nullptr);
    builder.cleanup();
    return true;
}

TEST(test_sb_align_overshoot) {
    StrBuilder builder;
    builder.append("ab", 2);
    builder.align(8);
    TEST_ASSERT(builder.count() == 8);
    TEST_ASSERT(builder.data()[2] == 0);
    builder.cleanup();
    return true;
}

TEST(test_sb_repeated_growth) {
    StrBuilder builder;
    builder.append("1234");
    builder.append("5678");
    builder.append("90");
    TEST_ASSERT(builder.count() == 10);
    TEST_ASSERT(builder.capacity() >= 10);
    builder.cleanup();
    return true;
}

TEST(test_sb_append_binary) {
    StrBuilder builder;
    const char bin[] = { '\x00', '\xFF', 'A', '\x7F' };
    builder.append(bin, 4);
    TEST_ASSERT(builder.count() == 4);
    TEST_ASSERT((u8)builder.data()[0] == 0x00);
    TEST_ASSERT((u8)builder.data()[1] == 0xFF);
    TEST_ASSERT((u8)builder.data()[2] == 'A');
    TEST_ASSERT((u8)builder.data()[3] == 0x7F);
    builder.cleanup();
    return true;
}

TEST(test_sb_nested_operations) {
    StrBuilder builder;
    builder.append("start", 5);
    builder.appendf(" %d", 42);
    builder.append(" end");
    builder.align(16);
    TEST_ASSERT(builder.count() == 16);
    TEST_ASSERT(memory_equals(builder.data(), 12, "start 42 end", 12));
    builder.cleanup();
    return true;
}

TEST(test_sb_to_cstring) {
    StrBuilder builder;
    builder.append("hello", 5);
    builder.append_null();
    const char* cstr = builder.data();
    TEST_ASSERT(cstr[0] == 'h');
    TEST_ASSERT(cstr[4] == 'o');
    TEST_ASSERT(cstr[5] == 0);
    builder.cleanup();
    return true;
}

TEST(test_sb_append_after_cleanup) {
    StrBuilder builder;
    builder.append("test", 4);
    builder.cleanup();
    builder.append("again", 5);
    TEST_ASSERT(builder.count() == 5);
    TEST_ASSERT(memory_equals(builder.data(), 5, "again", 5));
    builder.cleanup();
    return true;
}

TEST(test_sb_reserve_exact) {
    StrBuilder builder;
    builder.reserve(100);
    TEST_ASSERT(builder.capacity() == 100);
    builder.cleanup();
    return true;
}

TEST(test_sb_align_already_aligned) {
    StrBuilder builder;
    builder.append("ab", 2);
    builder.align(2);
    TEST_ASSERT(builder.count() == 2);
    builder.cleanup();
    return true;
}

TEST(test_sb_to_string_view_after_reset) {
    StrBuilder builder;
    builder.append("hello", 5);
    builder.reset();
    StrView sv = builder.to_string_view();
    TEST_ASSERT(sv.size == 0);
    builder.cleanup();
    return true;
}

void register_stringbuilder_tests(TestRunner& runner)
{
    runner.run_all(_tests);
}
