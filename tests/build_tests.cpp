#define EZBUILD_IMPLEMENTATION
#include "../ezbuild.hpp"

using namespace Sl;

int main(int argc, char** argv)
{
    rebuild_itself((ExecutableOptions{.incremental_build = true, .debug = true, .std = FlagsSTD::CPPLatest}),
                   argc,
                   argv,
                   "../ezbuild.hpp");

    bool force_rebuilt = was_script_rebuilt(argc, argv);

    ScopedLogger _(logger_colored);

    Cmd cmd {};
    cmd.start_build(ExecutableOptions {.incremental_build = true,
                                      .debug = true,
                                      .warnings = FlagsWarning::ALL,
                                      .std = FlagsSTD::CPPLatest});

    cmd.output_file("test_runner");
    cmd.output_folder(".ezbuild");

    cmd.add_source_file("Test_Main.cpp");
    cmd.add_source_file("Test_Allocators.cpp");
    cmd.add_source_file("Test_HashMap.cpp");
    cmd.add_source_file("Test_StringView.cpp");
    cmd.add_source_file("Test_StringBuilder.cpp");
    cmd.add_source_file("Test_Sl.cpp");
    cmd.add_source_file("Test_Ezbuild.cpp");

    bool run = true;
    if (!cmd.end_build(run, force_rebuilt))
        return EXIT_FAILURE;

    return EXIT_SUCCESS;
}