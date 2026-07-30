#pragma once
#include <stddef.h>
#include <stdio.h>

struct TestCase {
    const char* name;
    bool (*func)();
    TestCase* next;
};

struct TestRunner {
    int64_t passed = 0;
    int64_t failed = 0;

    void run(const char* name, bool (*test)()) {
        bool ok = test();
        if (ok)
            ++passed;
        else {
            ++failed;
            fprintf(stderr, "  FAIL %s\n", name);
        }
    }

    void run_all(TestCase*& list) {
        for (auto* tc = list; tc; tc = tc->next)
            run(tc->name, tc->func);
        list = nullptr;
    }
};

struct TestRegister {
    TestRegister(const char* name, bool (*func)(), TestCase*& list) {
        list = new TestCase{name, func, list};
    }
};

#define TEST_CONCAT_IMPL(a, b) a##b
#define TEST_CONCAT(a, b) TEST_CONCAT_IMPL(a, b)

#define TEST(name)                                                         \
    static bool name();                                                    \
    static TestRegister TEST_CONCAT(_reg_, __LINE__)(#name, name, _tests);\
    static bool name()

#define TEST_ASSERT(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "  [ASSERT] %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        return false; \
    } \
} while(0)
