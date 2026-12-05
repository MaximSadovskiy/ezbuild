#define EZBUILD_IMPLEMENTATION
#include "../../ezbuild.hpp"

using namespace Sl;

void custom(LogLevel level, const char* const format, va_list args)
{
    if (level == LOG_ERROR) {
        // Write something to file..
        return;
    }

    printf("---------------\n");
    printf("{CustomLog} ");
    vprintf(format, args);
    printf("---------------\n");
}

int main(int argc, char **argv)
{
    rebuild_itself(ExecutableOptions{}, argc, argv, "../../ezbuild.hpp");
    {
        // You can set your custom logger:
        log_set_current(custom);

        log("test\n");

        log_set_current(logger_default);
    }

    {
        // Or you can enable colored logging in this scope
        ScopedLogger _(logger_colored);

        int count = 0;
        log("Colored logger example:\n");
        log("  "); log_trace("Trace message! %d\n", ++count);
        log("  "); log_info("Info message! %d\n", ++count);
        log("  "); log_warning("Warning message! %d\n", ++count);
        log("  "); log_error("Error message! %d\n", ++count);
        log("  "); log_level(LOG_TRACE, "Custom level warning %d\n", ++count);
    }
    
    printf("---------------\n");

    {
        // Or you can keep the current logger and only raise the minimum level in this scope
        ScopedLogMinLevel _(LOG_WARNING);
        printf("Visibility logger example:\n");

        log_trace("You cannot see this trace message\n");
        log_info("You cannot see this info message\n");
        printf("  "); log_warning("But warnings and errors are visible\n");
        printf("  "); log_error("This one is visible too\n");
    }

    {
        // Disable logging in this scope
        ScopedLogger _(logger_muted);
        log_error("You cannot see this message\n");
    }

    // Logger handler returned to logger_default()
}
