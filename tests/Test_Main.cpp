#include <stdio.h>
#include <stdint.h>

#define EZBUILD_IMPLEMENTATION
#include "../ezbuild.hpp"

#include "Test.hpp"

void register_allocator_tests(TestRunner&);
void register_strview_tests(TestRunner&);
void register_hashmap_tests(TestRunner&);
void register_stringbuilder_tests(TestRunner&);
void register_sl_tests(TestRunner&);
void register_ezbuild_tests(TestRunner&);

int main()
{
    TestRunner runner;

    register_allocator_tests(runner);
    register_strview_tests(runner);
    register_hashmap_tests(runner);
    register_stringbuilder_tests(runner);
    register_sl_tests(runner);
    register_ezbuild_tests(runner);

    auto total = runner.passed + runner.failed;
    fprintf(stdout, "\nResults: %lld/%lld passed", runner.passed, total);
    if (runner.failed > 0)
        fprintf(stdout, ", %lld/%lld failed", runner.failed, total);
    fprintf(stdout, "\n");

    return runner.failed > 0 ? 1 : 0;
}
