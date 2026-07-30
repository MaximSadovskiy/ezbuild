#include "../Sl.hpp"
#include "Test.hpp"

using namespace Sl;

namespace { TestCase* _tests = nullptr; }

TEST(test_sv_uninitialized) {
    StrView sv{nullptr, (usize)0};
    TEST_ASSERT(sv.data == nullptr);
    TEST_ASSERT(sv.size == 0);
    return true;
}

TEST(test_sv_from_cstr) {
    const char* s = "hello";
    StrView sv{s};
    TEST_ASSERT(sv.data == s);
    TEST_ASSERT(sv.size == 5);
    return true;
}

TEST(test_sv_from_data_size) {
    StrView sv{"hello", 5};
    TEST_ASSERT(sv.size == 5);
    TEST_ASSERT(sv.data[0] == 'h');
    return true;
}

TEST(test_sv_empty) {
    StrView sv{""};
    TEST_ASSERT(sv.size == 0);
    return true;
}

TEST(test_sv_compare_equal) {
    StrView a{"hello", 5};
    StrView b{"hello", 5};
    TEST_ASSERT(a.compare(b) == 0);
    return true;
}

TEST(test_sv_compare_less) {
    StrView a{"apple", 5};
    StrView b{"zebra", 5};
    TEST_ASSERT(a.compare(b) < 0);
    TEST_ASSERT(b.compare(a) > 0);
    return true;
}

TEST(test_sv_equals) {
    StrView a{"test", 4};
    StrView b{"test", 4};
    StrView c{"different", 9};
    TEST_ASSERT(a.equals(b));
    TEST_ASSERT(!a.equals(c));
    return true;
}

TEST(test_sv_find_first_char) {
    StrView sv{"hello world", 11};
    TEST_ASSERT(sv.find_first(' ') == 5);
    TEST_ASSERT(sv.find_first('z') == StrView::INVALID_INDEX);
    TEST_ASSERT(sv.find_first('h') == 0);
    TEST_ASSERT(sv.find_first('d') == 10);
    return true;
}

TEST(test_sv_find_first_str) {
    StrView sv{"hello world", 11};
    StrView sub{"world", 5};
    StrView missing{"xyz", 3};
    TEST_ASSERT(sv.find_first(sub) == 6);
    TEST_ASSERT(sv.find_first(missing) == StrView::INVALID_INDEX);
    return true;
}

TEST(test_sv_find_last) {
    StrView sv{"abracadabra", 11};
    TEST_ASSERT(sv.find_last('a') == 10);
    TEST_ASSERT(sv.find_last('z') == StrView::INVALID_INDEX);
    return true;
}

TEST(test_sv_chop_left) {
    StrView sv{"hello world", 11};
    StrView chopped = sv.chop_left(6);
    TEST_ASSERT(chopped.size == 6);
    TEST_ASSERT(sv.size == 5);
    TEST_ASSERT(chopped.data[0] == 'h');
    TEST_ASSERT(sv.data[0] == 'w');
    return true;
}

TEST(test_sv_chop_right) {
    StrView sv{"hello world", 11};
    StrView chopped = sv.chop_right(6);
    TEST_ASSERT(chopped.size == 6);
    TEST_ASSERT(sv.size == 5);
    TEST_ASSERT(chopped.data[0] == ' ');
    TEST_ASSERT(sv.data[0] == 'h');
    return true;
}

TEST(test_sv_trim_left_whitespace) {
    StrView sv{"   hello", 8};
    sv.trim_left();
    TEST_ASSERT(sv.size == 5);
    TEST_ASSERT(sv.data[0] == 'h');
    return true;
}

TEST(test_sv_trim_right_whitespace) {
    StrView sv{"hello   ", 8};
    sv.trim_right();
    TEST_ASSERT(sv.size == 5);
    return true;
}

TEST(test_sv_trim_both) {
    StrView sv{"  hello  ", 9};
    sv.trim();
    TEST_ASSERT(sv.size == 5);
    TEST_ASSERT(sv.data[0] == 'h');
    return true;
}

TEST(test_sv_trim_left_char) {
    StrView sv{"...hello", 8};
    sv.trim_left_char('.');
    TEST_ASSERT(sv.size == 5);
    return true;
}

TEST(test_sv_trim_right_char) {
    StrView sv{"hello...", 8};
    sv.trim_right_char('.');
    TEST_ASSERT(sv.size == 5);
    return true;
}

TEST(test_sv_starts_with) {
    StrView sv{"hello world", 11};
    StrView prefix{"hello", 5};
    StrView wrong{"world", 5};
    TEST_ASSERT(sv.starts_with(prefix));
    TEST_ASSERT(!sv.starts_with(wrong));
    return true;
}

TEST(test_sv_ends_with) {
    StrView sv{"hello world", 11};
    StrView suffix{"world", 5};
    StrView wrong{"hello", 5};
    TEST_ASSERT(sv.ends_with(suffix));
    TEST_ASSERT(!sv.ends_with(wrong));
    return true;
}

TEST(test_sv_split_by_char) {
    StrView sv{"a,b,c,d", 7};
    LocalArray<StrView> parts{get_global_allocator()};
    sv.split_by_char(parts, ',');
    TEST_ASSERT(parts.count() == 4);
    TEST_ASSERT(parts[0].equals(StrView{"a", 1}));
    TEST_ASSERT(parts[1].equals(StrView{"b", 1}));
    TEST_ASSERT(parts[2].equals(StrView{"c", 1}));
    TEST_ASSERT(parts[3].equals(StrView{"d", 1}));
    return true;
}

TEST(test_sv_sub_view) {
    StrView sv{"hello world", 11};
    StrView sub = sv.sub_view(6, 11);
    TEST_ASSERT(sub.size == 5);
    TEST_ASSERT(sub.data[0] == 'w');
    return true;
}

TEST(test_sv_at) {
    StrView sv{"abc", 3};
    TEST_ASSERT(sv.at(0) == 'a');
    TEST_ASSERT(sv.at(2) == 'c');
    TEST_ASSERT(sv.at(3) == StrView::INVALID_INDEX);
    return true;
}

TEST(test_sv_hash_equal) {
    StrView a{"hello", 5};
    StrView b{"hello", 5};
    TEST_ASSERT(a.hash(0, a, hasher_fn_default) == b.hash(0, b, hasher_fn_default));
    return true;
}

TEST(test_sv_hash_different) {
    StrView a{"hello", 5};
    StrView b{"world", 5};
    TEST_ASSERT(a.hash(0, a, hasher_fn_default) != b.hash(0, b, hasher_fn_default));
    return true;
}

TEST(test_sv_find_last_nonexistent) {
    StrView sv{"abc", 3};
    TEST_ASSERT(sv.find_last('d') == StrView::INVALID_INDEX);
    return true;
}

TEST(test_sv_find_last_empty) {
    StrView sv{"", 0};
    TEST_ASSERT(sv.find_last('a') == StrView::INVALID_INDEX);
    return true;
}

TEST(test_sv_equals_different_sizes) {
    StrView a{"hello", 5};
    StrView b{"hello world", 11};
    TEST_ASSERT(!a.equals(b));
    return true;
}

TEST(test_sv_chop_left_zero) {
    StrView sv{"hello", 5};
    StrView chopped = sv.chop_left(0);
    TEST_ASSERT(chopped.size == 0);
    TEST_ASSERT(sv.size == 5);
    TEST_ASSERT(sv.data[0] == 'h');
    return true;
}

void register_strview_tests(TestRunner& runner)
{
    runner.run_all(_tests);
}
