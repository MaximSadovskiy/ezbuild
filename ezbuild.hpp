// You can config this values, by defining macro, before including this file
//
// This will include implementation of this library to the current translation unit
//  #define EZBUILD_IMPLEMENTATION
//
// This will enable debug info of builder script and also will show trace of building commands
//  #define EZBUILD_DEBUG
//
// This will disable automatically setting console to UTF-8 on Windows (Does nothing on other OS..)
//  #define EZBUILD_DONT_SET_CONSOLE
//
// This will controll max size of error message buffer (If you don't understand, best to leave it default)
//  #define EZBUILD_ERROR_MESSAGE_SIZE (size)

#if defined(EZBUILD_IMPLEMENTATION)
#   define SL_IMPLEMENTATION
#   include "Sl.hpp"
#   undef SL_IMPLEMENTATION
#endif //EZBUILD_IMPLEMENTATION

#ifndef EZBUILD_H
#define EZBUILD_H

#include "Sl.hpp"

// Macros to safely cast char* to wchar_t* without -Wcast-align warnings
#define EZBUILD_WIDEN(ptr) static_cast<const wchar_t*>(static_cast<const void*>(ptr))
// Raw UTF-16 bytes of a wide literal, excluding the final null code unit
#define EZ_WIDE_BYTES(lit) Sl::StrView(static_cast<const char*>(static_cast<const void*>(lit)), sizeof(lit) - sizeof((lit)[0]))

#ifdef _WIN32
#   define WIN32_LEAN_AND_MEAN
#   include <windows.h>
#else
#   include <fcntl.h>
#   include <errno.h>
#   include <string.h>
#   include <unistd.h>
#   include <dirent.h>
#   include <sys/types.h>
#   include <sys/stat.h>
#   include <sys/wait.h>
#endif // _WIN32

#ifndef EZBUILD_ERROR_MESSAGE_SIZE
#   define EZBUILD_ERROR_MESSAGE_SIZE (1024 * 8)
#endif // !EZBUILD_ERROR_MESSAGE_SIZE

namespace Sl
{
    #ifdef _WIN32
        typedef HANDLE ProcessID;
        typedef HANDLE ThreadId;
        typedef HANDLE ProcessDescriptor;
        typedef HANDLE FileHandle;
        typedef FILETIME FileTimeUnit;
        #define INVALID_PROCESS INVALID_HANDLE_VALUE
        #define INVALID_FILE_HANDLE static_cast<FileHandle>(INVALID_HANDLE_VALUE)
    #else
        typedef int ProcessID;
        typedef int ThreadId;
        typedef int ProcessDescriptor;
        typedef int FileHandle;
        typedef time_t FileTimeUnit;
        #define INVALID_PROCESS -1
        #define INVALID_FILE_HANDLE static_cast<FileHandle>(-1)
    #endif // _WIN32

    struct Process;
    struct Processes;
    struct SystemInfo;
    struct ExecutableOptions;
    struct CmdOptions;
    struct FileTime;
    struct FileEntry;

    enum class FlagsFile
    {
        FILE_OPEN_READ       = 1 << 0,
        FILE_OPEN_WRITE      = 1 << 1,
        FILE_OPEN_EXECUTE    = 1 << 2,
        FILE_OPEN_READ_WRITE = FILE_OPEN_READ | FILE_OPEN_WRITE,
        FILE_OPEN_ALL        = FILE_OPEN_READ | FILE_OPEN_WRITE | FILE_OPEN_EXECUTE,
    };
    s32 operator|(FlagsFile a, FlagsFile b);
    s32 operator&(FlagsFile a, FlagsFile b);
    FlagsFile& operator|=(FlagsFile& a, FlagsFile b);

    enum class FlagsWarning
    {
        NONE = 0,
        NORMAL,      // -Wall or /W3 in msvc, because its shits a lot of useless warnings
        ALL,         // -Wall or /W4 in msvc
        ALL_FATAL,   // -Wall -Wfatal-errors, fatal means it will stop compilation at the first error (MSVC can't do that)
        EXTRA,       // -Wall -Wextra
        EXTRA_FATAL, // -Wall -Wextra -Wfatal-errors
        VERBOSE,     // -Wall -Wextra -Wpedantic
        EnumSize
    };

    enum class FlagsOptimization
    {
        NONE = 0,
        BASIC,     // -O1
        NORMAL,    // -O2
        SIZE,      // -Os
        SPEED,     // -Ofast
        ALL,       // -O3
        EnumSize
    };

    enum class FlagsSTD
    {
        NONE = 0,
        C99,       // -std=c99
        C11,       // -std=c11
        CPP14,     // -std=c++14
        C17,       // -std=c17
        CPP20,     // -std=c++20
        CPPLatest, // -std=c++2x..
        C2X,       // -std=c2x
        EnumSize
    };

    enum class FlagsExecutableType
    {
        EXECUTABLE = 0,
        STATIC_LIB,
        DYNAMIC_LIB,
        EnumSize
    };

    enum class FlagsCompiler
    {
        UNKNOWN = 0,
        MSVC,
        CLANG,
        GCC,
        EnumSize
    };

    enum class FlagsSystem
    {
        UNKNOWN = 0,
        WINDOWS,
        MACOS,
        LINUX,
        BSD,
        ANDROID,
        EnumSize
    };

    enum class FileType
    {
        NORMAL = 0,
        DIRECTORY,
        SYMLINK,
        OTHER,
        EnumSize
    };

    enum Result
    {
        SL_ERROR = -1,
        SL_FALSE = 0,
        SL_TRUE  = 1,
    };





    // Checks if build script needs to be rebuilt and reruns it
    #define rebuild_itself_force(options, argc, argv, ...) Sl::rebuild_itself_args(true, (options), (argc), (argv), __FILE__, __VA_ARGS__, NULL)
    #define rebuild_itself(options, argc, argv, ...) Sl::rebuild_itself_args(false, (options), (argc), (argv), __FILE__, __VA_ARGS__, NULL)
    void rebuild_itself_args(bool force, ExecutableOptions options, int argc, char **argv, const char *source_path, ...);
    // If build script was rebuilt last time - returns true
    bool was_script_rebuilt(int argc, char** argv);
    // Compares time of depency files with provided file. If true, that means file needs to be rebuilt. Useful for non C/C++ builds.
    Result file_needs_rebuilt(NullStrView file, LocalArray<NullStrView>& dependency_files);
    // Must-have for incremental builds. This function checks depencies of C/C++ file by itself (for example #include "...").
    Result file_needs_rebuilt_cpp(NullStrView obj, NullStrView src_file, NullStrView output_folder = NullStrView(), NullStrView custom_compiler = NullStrView(), HashMap<StrView, FileTimeUnit, StrView::hash>* memoization = nullptr);
    // Checks if provided argument is supported for current compiler
    bool is_flag_supported_cpp(StrView expected_flag);
    // Returns all supported flags for current compiler
    bool get_supported_flags(Array<StrView>& flags_out);
    bool create_folder(NullStrView folder, bool return_error_if_folder_exist = false);
    bool create_folders(NullStrView folder, bool return_error_if_any_folder_exist = false);
    bool delete_folder(NullStrView folder);
    bool is_file_exists(NullStrView file);
    bool create_file(NullStrView file, FileHandle& handle_out, bool return_error_if_file_exist = false, FlagsFile flags = FlagsFile::FILE_OPEN_WRITE);
    bool open_file(NullStrView file, FileHandle& handle_out, FlagsFile flags = FlagsFile::FILE_OPEN_READ);
    // Doesn't check for existence of file
    bool delete_file(NullStrView file);
    bool write_to_file(NullStrView file, const char* data, usize size);
    bool write_to_file(FileHandle file_handle, const char* data, usize size);
    bool rename_file(NullStrView from, NullStrView to);
    bool close_file(FileHandle file_handle);
    bool get_file_time(FileHandle file_handle, FileTime& file_time_out);
    bool get_file_size(FileHandle file_handle, usize& file_size_out);
    s32 compare_file_time(FileTimeUnit file_time1, FileTimeUnit file_time2);
    bool read_folder(NullStrView folder_path, Array<FileEntry>& files_out);
    bool read_entire_file(NullStrView file_path, StrBuilder& buffer);
    bool read_entire_file(FileHandle file_handle, StrBuilder& buffer);
    bool read_dependencies(NullStrView depency_path, Array<NullStrView>& depencies_out, NullStrView output_folder = NullStrView(), NullStrView custom_compiler = NullStrView());
    // Check if argument is set
    bool is_argument_set(StrView expected_arg, int argc, char** argv);
    SystemInfo get_system_info();
    usize get_last_error_code();
    const char* get_error_message();
    FlagsCompiler get_compiler();
    FlagsCompiler get_compiler_from_name(NullStrView compiler_name);
    const char* get_compiler_name(FlagsCompiler compiler = get_compiler(), bool is_cpp = true);
    // Checks if command can be executed from the current environment (searched the same way as the OS searches for commands).
    // If command contains '/' or '\', it will be treated as a path to the executable instead
    bool is_command_in_path(NullStrView command_name);
    FlagsSystem get_system();
    const char* get_system_name(FlagsSystem system = get_system());

    struct ExecutableOptions
    {
        bool is_cpp = true; // compile with C++ or C compiler
        bool incremental_build = true;
        bool debug = false;
        FlagsOptimization optimize = FlagsOptimization::NONE;
        FlagsWarning warnings = FlagsWarning::NONE;
        FlagsSTD std = FlagsSTD::NONE;
    };
    struct CmdOptions
    {
        bool reset_command = true;
        bool print_command = true;
        bool wait_command = true; // does nothing if async is not NULL
        Processes* async = nullptr;
        ProcessDescriptor* stdin_desc = nullptr;
        ProcessDescriptor* stdout_desc = nullptr;
        ProcessDescriptor* stderr_desc = nullptr;
    };
    // Main object of this library, it has two uses:
    //  1) You can use it, to run system processes
    //  2) You can build C/C++ files with it
    struct Cmd : StrBuilder {
        Cmd() {}
        template<typename... Args>
        Cmd(Args... args) {
            push(args...);
        }
        ~Cmd() {
            StrBuilder::cleanup();
            source_paths.cleanup();
            source_files.cleanup();
            source_files_output.cleanup();
            link_libraries.cleanup();
            link_libraries_paths.cleanup();
            linker_flags.cleanup();
            custom_flags.cleanup();
            custom_arguments.cleanup();
            defines.cleanup();
        }

        // This will push escaped strings to internal buffer, ultimately creating a "command"
        template<typename... Args>
        void push(Args... args) {
            auto process = [&](auto&& arg) {
                *this << std::forward<decltype(arg)>(arg);
                append(' ');
            };
            int expand_args[] = {0, (process(args), 0)...};
            UNUSED(expand_args);
        }
        // Execute current command, which in return gives you a Process struct
        Process execute(CmdOptions opt = {});
        // Print current command
        void print();
        // Trim current command
        void trim();
        // Reset internal command buffer
        void reset();
        // Full reset for reuse, preserves allocated memory
        void clear();
    // This functions are responsible for С/C++ build
    //-------------------------------------------------------------------
        // Starts the build, appending some commands to internal buffer
        void start_build(ExecutableOptions opt = {}, NullStrView custom_compiler = NullStrView());
        // End the build, flushing all the commands
        bool end_build(bool run, bool force_rebuilt = false);
    // Funtions down below can be called in between start_build() and end_build() in order to configure build steps
        // Set output file name to provided one
        void output_file(NullStrView file, bool contains_ext = false);
        // Sets the folder, where all temporary files will be generated (optional, by default ".build")
        void output_folder(NullStrView folder);
        // Add source file to build step
        void add_source_file(NullStrView file);
        // Add source files to build step from a array
        void add_source_files(const NullStrView* files, usize count);
        // Add source files from folder (This will add all .c and .cpp files from provided folder)
        bool include_sources_from_folder(NullStrView folder_path, bool recursive = false, bool (*filter)(NullStrView name) = nullptr);
        // Add include search path
        void add_include_path(StrView path);
        // Add include search paths from a array
        void add_include_paths(const StrView* paths, usize count);
        // Add define
        void add_define(StrView define_str);
        // Add defines from a array
        void add_defines(const StrView* defines, usize count);
        // Add library file to build step
        void link_library(StrView lib);
        // Add library files to build step from a array
        void link_libraries_batch(const StrView* libs, usize count);
        // Add library search path
        void add_library_path(StrView path);
        // Add custom compiler flag (Would not be checked for validity)
        void add_cpp_flag(StrView flag);
        // Add custom linker flag (Would not be checked for validity)
        void add_linker_flag(StrView flag);
        // Add custom argument when running already built executable
        void add_run_argument(StrView arg);
    // This functions is used during build step, they are internal, not meant to used directly.
    // But they can be useful, if you need some sophisticated build step outside of provided ones.
        // Pushes output flag into internal buffer
        void push_flag_output(FlagsCompiler compiler, bool output_to_obj = false);
        // Pushes debug flag into internal buffer
        void push_flag_debug(FlagsCompiler compiler);
        // Pushes optimization flag into internal buffer
        void push_flag_optimization(FlagsOptimization optimization, FlagsCompiler compiler);
        // Pushes warning flag into internal buffer
        void push_flag_warning(FlagsWarning warning, FlagsCompiler compiler);
        // Pushes std flag into internal buffer
        void push_flag_std(FlagsSTD std, bool cpp, FlagsCompiler compiler);
        void link_common_win_libraries();
        void append_libraries();
        void append_libraries_paths();
        void append_defines();
        void append_custom_flags();
        void append_linker_flags(FlagsCompiler compiler);
        void append_output_name(FlagsCompiler compiler, bool append_flag = true);
        void build_tree_of_folders(NullStrView file);
        // Returns compiler based on custom_compiler if set, otherwise detects system compiler
        FlagsCompiler get_effective_compiler();
        // Returns compiler name (or path) which is used in build commands
        NullStrView get_effective_compiler_name();
        // Checks that compiler can actually be executed (found in PATH or at provided path). If not - reports an error.
        // Must be called only after a compiler invocation failed, to explain the reason: searching PATH upfront would only waste time
        bool check_compiler_available();
        // Reads "ezbuild_info.txt" from the output folder. Returns false if it is missing, empty or was written by another compiler
        bool check_build_info();
        // Writes "ezbuild_info.txt" into the output folder, which remembers what compiler built the obj files
        void save_build_info();
        // Deletes obj files left in the output folder (and in its subfolders)
        void clean_output_folder(NullStrView folder);
        // Check if build is started, if not exits the program
        void check_start_build();
    public:
        Array<NullStrView> source_paths = {};
        Array<NullStrView> source_files = {};
        Array<NullStrView> source_files_output = {};
        Array<StrView>    link_libraries = {};
        Array<StrView>    link_libraries_paths = {};
        Array<StrView>    linker_flags = {};
        Array<StrView>    custom_flags = {};
        Array<StrView>    custom_arguments = {};
        Array<StrView>    defines = {};
        NullStrView        output_name = {"a", 1, true, false};
        NullStrView        _output_folder = {".build", 6, true, false};
        bool              _build_started = false;
        bool              output_contains_ext = false;
        bool              incremental_build = true;
        u32               max_concurrent_processes = 0;
        NullStrView        _custom_compiler = "";
        bool              is_cpp = true;
    };

    struct FileTime
    {
        FileTimeUnit creation_time;
        FileTimeUnit last_access_time;
        FileTimeUnit last_write_time;
    };

    struct FileEntry
    {
        NullStrView name; // String allocated by global allocator
        FileType type;

        FileEntry(NullStrView name, FileType type = FileType::NORMAL)
            : name(name), type(type)
        {}

        const char* get_type_name() const;
    };

    struct Process
    {
        ProcessID id;
        ProcessID threadId;
        bool done;
        bool error_happened;

        Process()
            : id(INVALID_PROCESS), threadId(INVALID_PROCESS), done(false), error_happened(false)
        {}
        Process(ProcessID id, ThreadId threadId = INVALID_PROCESS)
            : id(id), threadId(threadId), done(false), error_happened(false)
        {}

        bool wait();
        bool is_finished();
    };

    struct Processes : Array<Process>
    {
        ~Processes() {
            wait_all();
        }
        bool wait_all(bool clear_array = true);
        bool reap_finished();
        bool wait_any();
    };

    struct SystemInfo
    {
        usize number_of_processors = 0;
        usize page_size = 0;
        usize available_memory = 0;
        usize total_memory = 0;
    };
} // namespace Sl
#endif // EZBUILD_H

#if defined(EZBUILD_IMPLEMENTATION)
namespace Sl
{
    SystemInfo get_system_info()
    {
        SystemInfo info = {};
    #ifdef _WIN32
        SYSTEM_INFO sysInfo;
        GetSystemInfo(&sysInfo);
        info.number_of_processors = sysInfo.dwNumberOfProcessors;
        info.page_size            = sysInfo.dwPageSize;
        MEMORYSTATUSEX memInfo = {};
        memInfo.dwLength = sizeof(MEMORYSTATUSEX);
        GlobalMemoryStatusEx(&memInfo);
        info.available_memory = memInfo.ullAvailPhys;
        info.total_memory = memInfo.ullTotalPhys;
    #else
        long phys_pages           = sysconf(_SC_PHYS_PAGES);
        long avphys_pages         = sysconf(_SC_AVPHYS_PAGES);
        long processors           = sysconf(_SC_NPROCESSORS_ONLN);
        long page_size            = sysconf(_SC_PAGESIZE);
        info.number_of_processors = processors > 0 ? (usize)processors : 1;
        info.page_size            = page_size > 0 ? (usize)page_size : 0;
        info.total_memory         = phys_pages > 0 && page_size > 0 ? (usize)phys_pages * (usize)page_size : 0;
        info.available_memory     = avphys_pages > 0 && page_size > 0 ? (usize)avphys_pages * (usize)page_size : 0;
    #endif // !_WIN32
        return info;
    }

    inline static void report_error(const char* const format, ...) SL_PRINTF_FORMATER(1, 2);
    inline static void report_error(const char* const format, ...)
    {
        if (!log_level_enabled(LOG_ERROR)) return;

        // Lowered for the whole report so its LOG_EMPTY continuation is not filtered out
        va_list args;
        va_start(args, format);
        {
            ScopedLogMinLevel whole_report(LOG_EMPTY);
            log_va(LOG_ERROR, format, args);
            log(": %s", get_error_message());
            if (get_system() != FlagsSystem::WINDOWS)
                log("\n");
        }
        va_end(args);
    }

    inline static const char* error_string(StrView utf16_str, bool force = false)
    {
    #if defined(_WIN32)
        if (!force && !utf16_str.contains_non_ascii_char()) return utf16_str.data;

        s32 utf8Len = WideCharToMultiByte(CP_UTF8, 0, EZBUILD_WIDEN(utf16_str.data), -1, NULL, 0, NULL, NULL);
        if (utf8Len <= 0) {
            log_error("Conversion failed for UTF-16 string\n");
            return nullptr;
        }

        const usize utf8_size = (usize)utf8Len;
        auto* utf8_str_out = (char*)get_global_allocator()->allocate(utf8_size);
        if (WideCharToMultiByte(CP_UTF8, 0, EZBUILD_WIDEN(utf16_str.data), -1, utf8_str_out, utf8Len, NULL, NULL) == 0) {
            log_error("Conversion failed for UTF-16 string\n");
            return nullptr;
        }
        return (const char*)utf8_str_out;
    #else
        UNUSED(force);
        return utf16_str.data;
    #endif
    }

    inline static NullStrView utf8_to_utf16_windows(const char* ansi_str)
    {
        if (ansi_str == nullptr) return NullStrView{nullptr, 0};
    #if defined(_WIN32)
        s32 wideLen = MultiByteToWideChar(CP_UTF8, 0, ansi_str, -1, NULL, 0);
        if (wideLen <= 0) {
            log_error("Conversion failed for string: \"%s\"\n", ansi_str);
            return NullStrView{nullptr, 0};
        }

        const usize new_size = (usize)wideLen * sizeof(wchar_t);
        auto* wide_str_out = (wchar_t*) get_global_allocator()->allocate(new_size);
        if (MultiByteToWideChar(CP_UTF8, 0, ansi_str, -1, wide_str_out, wideLen) == 0) {
            log_error("Conversion failed for string: \"%s\"\n", ansi_str);
            return NullStrView{nullptr, 0};
        }
        return NullStrView((const char*)wide_str_out, new_size, true, true);
    #else
        return NullStrView(ansi_str);
    #endif
    }

    static const char* normalize_path(StrBuilder& builder, NullStrView path, bool& is_wide, bool force_wide = false)
    {
        const char* terminated_path;
        if (path.is_null_terminated) {
            terminated_path = path.data;
        } else {
            builder.append(path.data, path.size);
            terminated_path = builder.to_null_string_view(path.is_wide).data;
        }

        #ifdef _WIN32
            if (!path.is_wide && (force_wide || path.contains_non_ascii_char())) {
                is_wide = true;
                return utf8_to_utf16_windows(terminated_path).data;
            }
            else
                return terminated_path;
        #else
            UNUSED(force_wide);
            is_wide = path.is_wide;
            return terminated_path;
        #endif
    }

    s32 operator|(FlagsFile a, FlagsFile b)
    {
        return (static_cast<s32>(a) | static_cast<s32>(b));
    }
    s32 operator&(FlagsFile a, FlagsFile b)
    {
        return static_cast<s32>(a) & static_cast<s32>(b);
    }
    FlagsFile& operator|=(FlagsFile& a, FlagsFile b)
    {
        a = static_cast<FlagsFile>(a | b);
        return a;
    }

    bool is_file_exists(NullStrView file)
    {
        if (file.size == 0 || !file.data) return false;

        ScopedLogger mute(logger_muted);
        FileHandle file_handle = INVALID_FILE_HANDLE;

        if (!open_file(file, file_handle)) return false;

        return close_file(file_handle);
    }
    bool rename_file(NullStrView from, NullStrView to)
    {
        if (from.size == 0 || to.size == 0) return false;
        bool result = false;

        StrBuilder buffer_from(get_global_allocator());
        bool from_is_wide = from.is_wide;
        StrBuilder buffer_to(get_global_allocator());
        bool to_is_wide = to.is_wide;

        bool force_wide = false;
        if (from.contains_non_ascii_char() || to.contains_non_ascii_char()) {
            force_wide = true;
        }
        const char* file_from_path = normalize_path(buffer_from, from, from_is_wide, force_wide);
        const char* file_to_path = normalize_path(buffer_to, to, to_is_wide, force_wide);
    #if defined(_WIN32)
        if (from_is_wide || to_is_wide) {
            const WCHAR* from_wide = EZBUILD_WIDEN(file_from_path);
            const WCHAR* to_wide = EZBUILD_WIDEN(file_to_path);
            result = MoveFileExW(from_wide, to_wide, MOVEFILE_REPLACE_EXISTING);
        } else
            result = MoveFileExA(file_from_path, file_to_path, MOVEFILE_REPLACE_EXISTING);
    #else
        result = rename(file_from_path, file_to_path) == 0;
    #endif // !_WIN32
        if (!result) report_error("Could not rename file \"%s\" to \"%s\"", error_string(file_from_path, from_is_wide), error_string(file_to_path, to_is_wide));
        return result;
    }
    s32 compare_file_time(FileTimeUnit file_time1, FileTimeUnit file_time2)
    {
        // -1 = First is latter
        //  0 = They are equal
        //  1 = Second is latter
        #if defined(_WIN32)
            return (s32) CompareFileTime(&file_time1, &file_time2);
        #else
            // Unix times are seconds + nanoseconds (time_t + suseconds_t pattern)
            // u64 time1_ns = (u64)file_time1.seconds * 1000000000ULL + file_time1.nanoseconds;
            // u64 time2_ns = (u64)file_time2.seconds * 1000000000ULL + file_time2.nanoseconds;

            if (file_time1 < file_time2) return -1;
            if (file_time1 > file_time2) return 1;
            return 0;
        #endif // !_WIN32
    }
    bool get_file_time(FileHandle file_handle, FileTime& file_time_out)
    {
        bool result = false;

        #if defined(_WIN32)
            result = GetFileTime(file_handle, &file_time_out.creation_time,
                                              &file_time_out.last_access_time,
                                              &file_time_out.last_write_time);
        #else
            struct stat st;
            if (fstat(file_handle, &st) != 0) {
                result = false;
            } else {
                file_time_out.creation_time = (FileTimeUnit)st.st_ctime;
                file_time_out.last_access_time = (FileTimeUnit)st.st_atime;
                file_time_out.last_write_time = (FileTimeUnit)st.st_mtime;
                result = true;
            }
        #endif // !_WIN32

        if (!result) report_error("Could not get time");
        return result;
    }
    bool get_file_size(FileHandle file_handle, usize& file_size_out)
    {
        file_size_out = 0;
        bool result = false;

        #if defined(_WIN32)
            LARGE_INTEGER size = {};
            result = GetFileSizeEx(file_handle, &size);
            file_size_out = size.QuadPart < 0 ? 0 : (usize)size.QuadPart;
        #else
            struct stat st;
            if (fstat(file_handle, &st) != 0) {
                result = false;
            } else {
                file_size_out = (u64)st.st_size;
                result = true;
            }
        #endif // !_WIN32
        if (!result) {
            report_error("Could not get size of the file");
            return false;
        }
        return result;
    }
    bool write_to_file(NullStrView file, const char* data, usize size)
    {
        bool result = true;
        FileHandle file_handle = INVALID_FILE_HANDLE;
        if (!create_file(file, file_handle, false, FlagsFile::FILE_OPEN_READ_WRITE)) return false;
        if (!write_to_file(file_handle, data, size)) DEFER_RETURN(false);
    end:
        close_file(file_handle);
        return result;
    }
    bool write_to_file(FileHandle file_handle, const char* data, usize size)
    {
        if (file_handle == INVALID_FILE_HANDLE) return false;
        if (size == 0) return true;

        usize total_written = 0;
        usize write_size = 0;
    #ifdef _WIN32
        DWORD written_bytes = 0;
        do {
            write_size = size - total_written;
            if (write_size > 8192) write_size = 8192;
            auto* current_data_ptr = data + total_written;
            if (WriteFile(file_handle, current_data_ptr, (DWORD)write_size, &written_bytes, NULL)) {
                bool result = true;
                while (written_bytes == 0 && write_size > 0) {
                    // This means we need to retry, because write_size is too big
                    write_size /= 2;
                    result = WriteFile(file_handle, current_data_ptr, (DWORD)write_size, &written_bytes, NULL);
                    if (!result) break;
                }
                if (!result || written_bytes == 0) {
                    report_error("Could not write to file");
                    return false;
                }
                total_written += written_bytes;
            } else {
                report_error("Could not write to file");
                return false;
            }
        } while(total_written < size);
    #else
        do {
            write_size = size - total_written;
            if (write_size > 8192) write_size = 8192;
            const char* current_data_ptr = data + total_written;

            ssize_t written_bytes = write(file_handle, current_data_ptr, write_size);
            if (written_bytes < 0) {
                report_error("Could not write to file");
                return false;
            }
            if (written_bytes == 0 && write_size > 0) {
                // Retry with smaller size
                bool result = true;
                while (write_size > 1) {
                    write_size /= 2;
                    written_bytes = write(file_handle, current_data_ptr, write_size);
                    if (written_bytes > 0) break;
                    if (written_bytes < 0) {
                        result = false;
                        break;
                    }
                }
                if (!result || written_bytes == 0) {
                    report_error("Could not write to file");
                    return false;
                }
            }
            total_written += (usize)written_bytes;
        } while (total_written < size);
    #endif // !_WIN32
        return true;
    }
    bool create_file(NullStrView file, FileHandle& handle_out, bool return_error_if_file_exist, FlagsFile flags)
    {
        if (file.size == 0) return false;

        StrBuilder buffer(get_global_allocator());
        bool is_wide = file.is_wide;
        const char* file_path = normalize_path(buffer, file, is_wide);
    #ifdef _WIN32
        if (return_error_if_file_exist) {
            DWORD attributes;
            if (is_wide)
                attributes = GetFileAttributesW(EZBUILD_WIDEN(file_path));
            else
                attributes = GetFileAttributesA(file_path);
            if (attributes != INVALID_FILE_ATTRIBUTES) {
                log_error("Failed to create file: \"%s\" already exists\n", error_string(file_path, is_wide));
                return false;
            }
        }
        SECURITY_ATTRIBUTES sa; memory_zero(&sa, sizeof(SECURITY_ATTRIBUTES));
        sa.nLength = sizeof(SECURITY_ATTRIBUTES);
        sa.lpSecurityDescriptor = NULL;
        sa.bInheritHandle = TRUE;
        DWORD windows_flags = 0;
        if (flags & FlagsFile::FILE_OPEN_READ)    windows_flags |= GENERIC_READ;
        if (flags & FlagsFile::FILE_OPEN_WRITE)   windows_flags |= GENERIC_WRITE;
        if (flags & FlagsFile::FILE_OPEN_EXECUTE) windows_flags |= GENERIC_EXECUTE;

        if (is_wide) {
            handle_out = CreateFileW(EZBUILD_WIDEN(file_path),
                windows_flags,
                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                &sa,
                CREATE_ALWAYS,
                FILE_ATTRIBUTE_NORMAL,
                NULL);
        } else {
            handle_out = CreateFileA(file_path,
                windows_flags,
                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                &sa,
                CREATE_ALWAYS,
                FILE_ATTRIBUTE_NORMAL,
                NULL);
        }
    #else
        if (return_error_if_file_exist) {
            struct stat st;
            if (stat(file_path, &st) == 0) {
                log_error("Failed to create file: \"%s\" already exists\n", error_string(file_path, is_wide));
                return false;
            }
        }
        int unix_flags = 0;
        const bool want_read  = (flags & FlagsFile::FILE_OPEN_READ)  != 0;
        const bool want_write = (flags & FlagsFile::FILE_OPEN_WRITE) != 0;

        if (want_read && want_write) {
            unix_flags |= O_RDWR;
        } else if (want_write) {
            unix_flags |= O_WRONLY;
        } else if (want_read) {
            unix_flags |= O_RDONLY;
        } else {
            // No access flags requested; default to write-only
            unix_flags |= O_WRONLY;
        }
        unix_flags |= O_CREAT | O_TRUNC;

        mode_t mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH; // 0644
        handle_out = open(file_path, unix_flags, mode);
    #endif // _WIN32
        if (handle_out == INVALID_FILE_HANDLE) {
            report_error("Could not create file \"%s\"", error_string(file_path, is_wide));
            return false;
        }
        return true;
    }
    bool delete_file(NullStrView file)
    {
        if (file.size == 0 || !file.data) return false;

        StrBuilder buffer(get_global_allocator());
        bool is_wide = file.is_wide;
        const char* file_path = normalize_path(buffer, file, is_wide);

    #if defined(_WIN32)
        // Clear read-only attribute
        if (is_wide) {
            if (!SetFileAttributesW(EZBUILD_WIDEN(file_path), FILE_ATTRIBUTE_NORMAL)) {
                report_error("Could not change permissions of file \"%s\"", error_string(file_path, is_wide));
                return false;
            }
            if (!DeleteFileW(EZBUILD_WIDEN(file_path))) {
                report_error("Could not delete file \"%s\"", error_string(file_path, is_wide));
                return false;
            }
        } else {
            if (!SetFileAttributesA(file_path, FILE_ATTRIBUTE_NORMAL)) {
                report_error("Could not change permissions of file \"%s\"", error_string(file_path, is_wide));
                return false;
            }
            if (!DeleteFileA(file_path)) {
                report_error("Could not delete file \"%s\"", error_string(file_path, is_wide));
                return false;
            }
        }
    #else
        UNUSED(is_wide);
        struct stat st;
        if (lstat(file_path, &st) == 0) {
            // Clear write permission for owner, group, and others
            if (chmod(file_path, st.st_mode | S_IWUSR | S_IWGRP | S_IWOTH) != 0) {
                report_error("Could not change permissions of file \"%s\"", error_string(file_path));
                return false;
            }
        }
        if (unlink(file_path) != 0) {
            report_error("Could not delete file \"%s\"", error_string(file_path));
            return false;
        }
    #endif // _WIN32
        return true;
    }
    bool open_file(NullStrView file, FileHandle& handle_out, FlagsFile flags)
    {
        if (file.size == 0) return false;

        StrBuilder builder(get_global_allocator());
        bool is_wide = file.is_wide;
        const char* file_path = normalize_path(builder, file, is_wide);

    #ifdef _WIN32
        SECURITY_ATTRIBUTES sa; memory_zero(&sa, sizeof(SECURITY_ATTRIBUTES));
        sa.nLength = sizeof(SECURITY_ATTRIBUTES);
        sa.lpSecurityDescriptor = NULL;
        sa.bInheritHandle = TRUE;
        DWORD windows_flags = 0;
        if (flags & FlagsFile::FILE_OPEN_READ)    windows_flags |= GENERIC_READ;
        if (flags & FlagsFile::FILE_OPEN_WRITE)   windows_flags |= GENERIC_WRITE;
        if (flags & FlagsFile::FILE_OPEN_EXECUTE) windows_flags |= GENERIC_EXECUTE;

        if (is_wide) {
            handle_out = CreateFileW(EZBUILD_WIDEN(file_path),
                windows_flags,
                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                &sa,
                OPEN_EXISTING,
                NULL,
                NULL);
        } else {
            handle_out = CreateFileA(file_path,
                windows_flags,
                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                &sa,
                OPEN_EXISTING,
                NULL,
                NULL);
        }
    #else
        int unix_flags = O_RDONLY;
        if (flags & FlagsFile::FILE_OPEN_WRITE) {
            if (flags & FlagsFile::FILE_OPEN_READ)
                unix_flags = O_RDWR;
            else
                unix_flags = O_WRONLY;
        }
        handle_out = open(file_path, unix_flags);
    #endif // !_WIN32
        if (handle_out == INVALID_FILE_HANDLE) {
            report_error("Could not open file \"%s\"", error_string(file_path, is_wide));
            return false;
        }
        return true;
    }
    bool close_file(FileHandle file_handle)
    {
        if (file_handle == INVALID_FILE_HANDLE) return false;

        #ifdef _WIN32
            if (!CloseHandle(file_handle)) {
                report_error("Could not close file 0x%p", file_handle);
                return false;
            }
        #else
            if (file_handle <= 2) {  // Don't close stdin(0), stdout(1), stderr(2)
                log_error("Cannot close standard file descriptor %d\n", file_handle);
                return false;
            }
            if (close(file_handle) != 0) {
                report_error("Could not close file descriptor %d", file_handle);
                return false;
            }
        #endif // _WIN32
        return true;
    }
    bool create_folder(NullStrView folder, bool return_error_if_folder_exist)
    {
        if (folder.size == 0) return false;

        bool result = false;
        StrBuilder builder(get_global_allocator());
        bool is_wide = folder.is_wide;
        const char* folder_path = normalize_path(builder, folder, is_wide);
    #ifdef _WIN32
        if (!return_error_if_folder_exist) {
            DWORD attributes;
            if (is_wide)
                attributes = GetFileAttributesW(EZBUILD_WIDEN(folder_path));
            else
                attributes = GetFileAttributesA(folder_path);
            if (attributes != INVALID_FILE_ATTRIBUTES && attributes & FILE_ATTRIBUTE_DIRECTORY)
                return true;
        }
        SECURITY_ATTRIBUTES sa; memory_zero(&sa, sizeof(SECURITY_ATTRIBUTES));
        sa.nLength = sizeof(SECURITY_ATTRIBUTES);
        sa.lpSecurityDescriptor = NULL;
        sa.bInheritHandle = TRUE;

        BOOL result_windows;
        if (is_wide)
            result_windows = CreateDirectoryW(EZBUILD_WIDEN(folder_path), &sa);
        else
            result_windows = CreateDirectoryA(folder_path, &sa);
        result = (bool)result_windows;
    #else
        if (!return_error_if_folder_exist) {
            struct stat st;
            if (stat(folder_path, &st) == 0 && S_ISDIR(st.st_mode))
                return true;
        }
        mode_t mode = 0755;
        result = mkdir(folder_path, mode) == 0;
    #endif // _WIN32

        if (!result) report_error("Could not create folder \"%s\"", error_string(folder_path, is_wide));
        return result;
    }

    bool create_folders(NullStrView folder, bool return_error_if_any_folder_exist)
    {
        folder.trim_right_char('/');
        folder.trim_right_char('\\');
        if (folder.size == 0) return true;

        usize separator = folder.find_last('/');
        usize backslash = folder.find_last('\\');
        if (backslash != NullStrView::INVALID_INDEX && (separator == NullStrView::INVALID_INDEX || backslash > separator))
            separator = backslash;

        if (separator != NullStrView::INVALID_INDEX && separator > 0) {
            NullStrView parent = folder;
            parent.size = separator;
            parent.is_null_terminated = false;
            if (!create_folders(parent, return_error_if_any_folder_exist))
                return false;
        }

        return create_folder(folder, return_error_if_any_folder_exist);
    }
    bool delete_folder(NullStrView folder)
    {
        if (folder.size == 0) return false;

        bool result = false;
        StrBuilder builder(get_global_allocator());
        bool is_wide = folder.is_wide;
        const char* folder_path = normalize_path(builder, folder, is_wide);

    #ifdef _WIN32
        BOOL result_windows;
        if (is_wide) {
            result_windows = RemoveDirectoryW(EZBUILD_WIDEN(folder_path));
        } else {
            result_windows = RemoveDirectoryA(folder_path);
        }
        result = (bool)result_windows;
    #else
        result = rmdir(folder_path) == 0;
    #endif // _WIN32

        if (!result) report_error("Could not delete folder \"%s\"", error_string(folder_path, is_wide));
        return result;
    }


    static const char* duplicate_path(Allocator& allocator, const void* data, usize size, bool is_wide) noexcept
    {
        if (data == nullptr) return nullptr;
        const usize term_bytes = is_wide ? sizeof(wchar_t) : sizeof(char);
        auto* out = (char*)allocator.allocate(size + term_bytes);
        if (out == nullptr) return nullptr;
        memory_copy(out, size, data, size);
        memory_zero(out + size, term_bytes);
        return out;
    }

    bool read_folder(NullStrView folder_path, Array<FileEntry>& files_out)
    {
        if (folder_path.size == 0 || !folder_path.data) return false;

        StrBuilder folder_path_terminated(get_global_allocator());
        StrBuilder temp_path(get_global_allocator());
        bool is_wide = folder_path.is_wide;
        const char* file_path = normalize_path(temp_path, folder_path, is_wide);

    #if defined(_WIN32)
        usize path_size = is_wide ? memory_wstrlen(EZBUILD_WIDEN(file_path)) : memory_strlen(file_path);
        folder_path_terminated.append(file_path, path_size);

        if (!folder_path.ends_with("/*") && !folder_path.ends_with(EZ_WIDE_BYTES(L"/*"))) {
            if (folder_path.ends_with("/") || folder_path.ends_with(EZ_WIDE_BYTES(L"/"))) {
                if (is_wide) folder_path_terminated.append(EZ_WIDE_BYTES(L"*"));
                else folder_path_terminated.append("*");
            }
            else {
                if (is_wide) folder_path_terminated.append(EZ_WIDE_BYTES(L"/*"));
                else folder_path_terminated.append("/*");
            }
        }
        const auto folder_path_view = folder_path_terminated.to_null_string_view(is_wide);

        WIN32_FIND_DATAA data = {};
        WIN32_FIND_DATAW dataw = {};
        DWORD* attributes = nullptr;
        const char* cFileName = nullptr;
        HANDLE hFind = INVALID_HANDLE_VALUE;
        if (is_wide) {
            attributes = &dataw.dwFileAttributes;
            hFind = FindFirstFileW(EZBUILD_WIDEN(folder_path_view.data), &dataw);
            cFileName = (const char*)dataw.cFileName;
        } else {
            attributes = &data.dwFileAttributes;
            hFind = FindFirstFileA(folder_path_view.data, &data);
            cFileName = data.cFileName;
        }

        if (hFind != INVALID_HANDLE_VALUE) {
            BOOL result = true;
            do {
                usize file_size = 0;
                if (is_wide) file_size = memory_wstrlen(EZBUILD_WIDEN(cFileName));
                else file_size = memory_strlen(cFileName);

                bool ignore = false;
                if (memory_equals(cFileName, file_size, ".",   STR_LIT_SIZE(".")))   ignore = true;
                if (memory_equals(cFileName, file_size, "..",  STR_LIT_SIZE("..")))  ignore = true;
                if (memory_equals(cFileName, file_size, L".",  STR_LIT_SIZE(L".")))  ignore = true;
                if (memory_equals(cFileName, file_size, L"..", STR_LIT_SIZE(L".."))) ignore = true;

                FileType type = FileType::NORMAL;
                if (*attributes & FILE_ATTRIBUTE_REPARSE_POINT) type = FileType::SYMLINK;
                else if (*attributes & FILE_ATTRIBUTE_DIRECTORY) type = FileType::DIRECTORY;
                else if (*attributes & FILE_ATTRIBUTE_DEVICE) type = FileType::OTHER;
                if (!ignore) {
                    const char* name = duplicate_path(*get_global_allocator(), cFileName, file_size, is_wide);
                    if (name == nullptr) return false;
                    files_out.push(FileEntry(NullStrView{name, file_size, true, is_wide}, type));
                }
                if (is_wide)
                    result = FindNextFileW(hFind, &dataw);
                else
                    result = FindNextFileA(hFind, &data);
            } while (result);
        }

        if (hFind != INVALID_HANDLE_VALUE)
            FindClose(hFind);
        else {
            report_error("Could not read folder \"%s\"", error_string(folder_path_view, is_wide));
            return false;
        }
        return true;
    #else
        DIR* dir = opendir(file_path);
        if (!dir) {
            report_error("Could not read folder \"%s\"", error_string(file_path));
            return false;
        }

        bool success = true;
        while (true) {
            errno = 0;
            struct dirent* entry = readdir(dir);
            if (!entry) {
                if (errno != 0) {
                    report_error("Error reading folder \"%s\"", error_string(file_path));
                    success = false;
                }
                break;
            }

            StrView entry_name = entry->d_name;
            if (memory_equals(entry->d_name, entry_name.size, ".", 1))  continue;
            if (memory_equals(entry->d_name, entry_name.size, "..", 2)) continue;

            // Construct full path for stat
            StrBuilder full_path = {};
            full_path.append(folder_path);
            if (!folder_path.ends_with("/") && !entry_name.starts_with("/"))
                full_path.append("/");
            full_path.append(entry_name);
            const auto full_path_view = full_path.to_null_string_view();

            struct stat st;
            if (lstat(full_path_view.data, &st) == 0) {
                FileType type = FileType::NORMAL;
                if (S_ISDIR(st.st_mode)) {
                    type = FileType::DIRECTORY;
                } else if (S_ISLNK(st.st_mode)) {
                    type = FileType::SYMLINK;
                } else if (S_ISCHR(st.st_mode) || S_ISBLK(st.st_mode)) {
                    type = FileType::OTHER;
                }

                auto file_name_ptr = full_path_view.data + folder_path.size + (folder_path.ends_with("/") ? 0 : 1);
                auto* file_name = duplicate_path(*get_global_allocator(), file_name_ptr, entry_name.size, false);
                if (file_name == nullptr) {
                    success = false;
                } else {
                    files_out.push(FileEntry(NullStrView{file_name, entry_name.size, true, false}, type));
                }
            } else {
                // Failed to stat, treat as normal file
                auto* file_name = duplicate_path(*get_global_allocator(), entry->d_name, entry_name.size, false);
                if (file_name == nullptr) {
                    success = false;
                } else {
                    files_out.push(FileEntry(NullStrView{file_name, entry_name.size, true, false}, FileType::NORMAL));
                }
            }

            full_path.cleanup();
        }
        closedir(dir);
        return success;
    #endif // !_WIN32
    }
    bool get_supported_flags(Array<StrView>& flags)
    {
        Cmd cmd = {};
        cmd.set_allocator(get_global_allocator());

        StrView flag_path = "flag.temp";
        FileHandle output;
        if (!create_file(flag_path, output, false, FlagsFile::FILE_OPEN_READ_WRITE)) return false;
        const auto compiler = get_compiler();
        if (compiler == FlagsCompiler::CLANG)
            cmd.push("clang++", "--help");
        else if (compiler == FlagsCompiler::GCC)
            cmd.push("g++", "--help=warnings", "--help=common", "--help=optimizers", "--help=target");
        else if (compiler == FlagsCompiler::MSVC)
            cmd.push("cl", "/help", "/nologo");
        else
            cmd.push("cc", "--help");
        CmdOptions opt;
        opt.stdout_desc = &output;
        opt.print_command = false;
        if (!cmd.execute(opt).wait()) {
            close_file(output);
            delete_file(flag_path);
            return false;
        }
        close_file(output);

        StrBuilder buffer(get_global_allocator());
        if (!read_entire_file(flag_path, buffer)) {
            delete_file(flag_path);
            return false;
        }
        auto file_view = buffer.to_string_view();
        StrView slash = "";
        if (compiler == FlagsCompiler::MSVC)
            slash = "/";
        else
            slash = "  -";
        do {
            file_view.trim();
            const auto slash_index = file_view.find_first(slash);
            if (slash_index == StrView::INVALID_INDEX) break;

            file_view.chop_left(slash_index + slash.size - 1);
            auto end_of_flag = file_view.find_first_until(' ', '\n');
            if (end_of_flag == StrView::INVALID_INDEX) {
                file_view.chop_left(file_view.find_first('\n') + 1);
                continue;
            }
            auto flag = file_view.chop_left(end_of_flag);
            const auto equal_index = flag.find_first('=');
            if (equal_index != StrView::INVALID_INDEX)      flag.chop_right(flag.size - equal_index);
            const auto coma_index = flag.find_first(',');
            if (coma_index != StrView::INVALID_INDEX)       flag.chop_right(flag.size - coma_index);
            const auto left_index = flag.find_first('<');
            if (left_index != StrView::INVALID_INDEX)       flag.chop_right(flag.size - left_index);
            const auto colon_index = flag.find_first(':');
            if (colon_index != StrView::INVALID_INDEX)      flag.chop_right(flag.size - colon_index);
            const auto bracket_index = flag.find_first('[');
            if (bracket_index != StrView::INVALID_INDEX)    flag.chop_right(flag.size - bracket_index);
            const auto sqbracket_index = flag.find_first('{');
            if (sqbracket_index != StrView::INVALID_INDEX)  flag.chop_right(flag.size - sqbracket_index);
            flags.push(flag);
        } while(file_view.size > 0);
        delete_file(flag_path);
        return true;
    }
    bool is_flag_supported_cpp(StrView expected_flag)
    {
        Array<StrView> flags(get_global_allocator());
        if (!get_supported_flags(flags))
            return false;

        for (auto& flag : flags) {
            if (flag == expected_flag) {
                return true;
            }
        }
        return false;
    }
    bool read_entire_file(FileHandle file_handle, StrBuilder& buffer)
    {
        u64 file_size = 0;
        if (!get_file_size(file_handle, file_size)) return false;

        buffer.clear();
        buffer.resize(file_size);
        if (file_size == 0) return true;

    #ifdef _WIN32
        DWORD bytes_read = 0;
        usize read_size = 0;
        do {
            read_size = file_size - buffer.count();
            auto* current_data_ptr = buffer.data() + buffer.count();
            if (ReadFile(file_handle, current_data_ptr, (DWORD)read_size, &bytes_read, NULL)) {
                bool result = true;
                while (bytes_read == 0 && read_size > 0) {
                    // This means we need to retry, because read_size is too big
                    read_size /= 2;
                    result = ReadFile(file_handle, current_data_ptr, (DWORD)read_size, &bytes_read, NULL);
                    if (!result)
                        break;
                }
                if (!result || bytes_read == 0) {
                    report_error("Could not read file");
                    return false;
                }
                buffer.set_count(buffer.count() + bytes_read);
            } else {
                report_error("Could not read file");
                return false;
            }
        } while(file_size > 0 && buffer.count() < file_size);
    #else
        usize read_size = file_size;
        usize total_read = 0;

        while (read_size > 0) {
            ssize_t bytes_read = read(file_handle, buffer.data() + total_read, read_size);
            if (bytes_read < 0) {
                while (read_size > 1) {
                    read_size /= 2;
                    bytes_read = read(file_handle, buffer.data() + total_read, read_size);
                    if (bytes_read >= 0) {
                        break;
                    }
                }
                if (bytes_read < 0) {
                    report_error("Could not read file");
                    return false;
                }
            }
            if (bytes_read == 0) break; // EOF

            total_read += (usize)bytes_read;
            read_size = file_size - total_read;
        }
        buffer.set_count(total_read);
    #endif // !_WIN32

        return true;
    }
    bool read_entire_file(NullStrView file_path, StrBuilder& buffer)
    {
        FileHandle file_handle = INVALID_FILE_HANDLE;
        if (!open_file(file_path, file_handle)) return false;

        bool result = read_entire_file(file_handle, buffer);
        close_file(file_handle);
        return result;
    }
    Result file_needs_rebuilt(NullStrView file, LocalArray<NullStrView>& dependency_files)
    {
        Result result = Result::SL_FALSE;
        FileHandle h;
        if (!open_file(file, h)) return Result::SL_ERROR;

        FileTime dependency_time;
        FileTime file_time;
        if (!get_file_time(h, file_time)) {
            DEFER_RETURN(Result::SL_ERROR);
        }

        for (auto& dependency : dependency_files) {
            FileHandle dependency_h;
            if (!open_file(dependency, dependency_h)) {
                DEFER_RETURN(Result::SL_ERROR);
            }
            auto res = get_file_time(dependency_h, dependency_time);
            close_file(dependency_h);
            if (!res) {
                DEFER_RETURN(Result::SL_ERROR);
            }
            if (compare_file_time(file_time.last_write_time, dependency_time.last_write_time) < 0) {
                DEFER_RETURN(Result::SL_TRUE);
            }
        }
    end:
        close_file(h);
        return result;
    }

    bool Processes::wait_all(bool clear_array)
    {
        bool success = true;
        for (auto& proc : *this) {
            success &= proc.wait();
        }
        if (clear_array) clear();
        return success;
    }

    bool Process::is_finished()
    {
        if (done)
            return true;
        if (id == INVALID_PROCESS) {
            done = true;
            error_happened = true;
            return true;
        }

    #if defined(_WIN32)
        DWORD status = WaitForSingleObject(id, 0);
        if (status == WAIT_TIMEOUT)
            return false;
        if (status == WAIT_OBJECT_0)
            return true;

        report_error("Could not check process 0x%p", id);
        done = true;
        error_happened = true;
        return true;
    #else
        int status = 0;
        pid_t result = waitpid(id, &status, WNOHANG);
        if (result == 0)
            return false;
        if (result < 0) {
            report_error("Could not check process %d", id);
            done = true;
            error_happened = true;
            return true;
        }

        bool ok = true;
        if (WIFEXITED(status)) {
            int exit_code = WEXITSTATUS(status);
            if (exit_code != 0) {
                log_error("Process %d exited with code %d\n", id, exit_code);
                ok = false;
            }
        } else if (WIFSIGNALED(status)) {
            log_error("Command process was terminated by signal %d\n", WTERMSIG(status));
            ok = false;
        }

        done = true;
        if (!ok)
            error_happened = true;
        return true;
    #endif
    }

    bool Processes::reap_finished()
    {
        bool success = true;
        usize i = 0;
        while (i < count()) {
            if (get_unsafe(i).is_finished()) {
                success &= get_unsafe(i).wait();
                remove_unordered(i);
            } else {
                ++i;
            }
        }
        return success;
    }

    bool Processes::wait_any()
    {
        if (!reap_finished())
            return false;
        if (count() == 0)
            return true;

    #if defined(_WIN32)
        #ifndef MAXIMUM_WAIT_OBJECTS
            #define MAXIMUM_WAIT_OBJECTS 64
        #endif // !MAXIMUM_WAIT_OBJECTS

        const usize max_wait_objects = MAXIMUM_WAIT_OBJECTS;
        if (count() > max_wait_objects)
            return wait_all();

        HANDLE handles[MAXIMUM_WAIT_OBJECTS];
        const DWORD proc_count = (DWORD)count();
        for (usize i = 0; i < (usize)proc_count; ++i) {
            handles[i] = get_unsafe(i).id;
        }

        DWORD status = WaitForMultipleObjects(proc_count, handles, FALSE, INFINITE);
        if (status >= WAIT_OBJECT_0 + proc_count) {
            report_error("Could not wait on child processes");
            return false;
        }

        usize index = (usize)(status - WAIT_OBJECT_0);
        bool ok = get_unsafe(index).wait();
        remove_unordered(index);
        return ok;
    #else
        int status = 0;
        pid_t pid;
        do {
            pid = waitpid((pid_t)-1, &status, 0);
        } while (pid < 0 && errno == EINTR);

        if (pid < 0) {
            if (errno == ECHILD) {
                clear();
                return true;
            }

            report_error("Could not wait on child process");
            return false;
        }

        usize index = Array<Process>::INVALID_INDEX;
        for (usize i = 0; i < count(); ++i) {
            if (get_unsafe(i).id == (ProcessID)pid) {
                index = i;
                break;
            }
        }

        if (index == Array<Process>::INVALID_INDEX) {
            report_error("Could not find child process %d", (int)pid);
            return false;
        }

        bool ok = true;
        if (WIFEXITED(status)) {
            int exit_code = WEXITSTATUS(status);
            if (exit_code != 0) {
                log_error("Process %d exited with code %d\n", (int)pid, exit_code);
                ok = false;
            }
        } else if (WIFSIGNALED(status)) {
            log_error("Command process was terminated by signal %d\n", WTERMSIG(status));
            ok = false;
        }

        Process& proc = get_unsafe(index);
        proc.done = true;
        if (!ok)
            proc.error_happened = true;

        remove_unordered(index);
        return ok;
    #endif
    }

    bool Process::wait()
    {
        bool result = true;
        if (id == INVALID_PROCESS)
            return false;
        if (done)
            return !error_happened;

    #if defined(_WIN32)
        DWORD exit_status = EXIT_FAILURE;

        if (WaitForSingleObject(id, INFINITE) == WAIT_FAILED) {
            report_error("Could not wait on process 0x%p", id);
            DEFER_RETURN(false);
        }

        if (!GetExitCodeProcess(id, &exit_status)) {
            report_error("Could not get exit code of process 0x%zx", (usize)id);
            DEFER_RETURN(false);
        }

        if (exit_status != 0) {
            log_error("Process 0x%zx exited with exit code %lu\n", (usize)id, exit_status);
            DEFER_RETURN(false);
        }
    end:
        CloseHandle(id);
        if (threadId != INVALID_PROCESS) {
            CloseHandle(threadId);
            threadId = INVALID_HANDLE_VALUE;
        }
    #else
        int status;
        int exit_code;

        if (waitpid(id, &status, 0) < 0) {
            report_error("Could not wait on process %d", id);
            DEFER_RETURN(false);
        }
        if (WIFEXITED(status)) {
            exit_code = WEXITSTATUS(status);
            if (exit_code != 0) {
                log_error("Process %d exited with code %d\n", id, exit_code);
                DEFER_RETURN(false);
            }
        }
        if (WIFSIGNALED(status)) {
            log_error("Command process was terminated by signal %d\n", WTERMSIG(status));
            DEFER_RETURN(false);
        }
    end:
    #endif // !_WIN32
        done = true;
        if (!result) error_happened = true;
        return !error_happened;
    }

    Process Cmd::execute(CmdOptions opt)
    {
        trim();
        if (opt.print_command)
            print();
        Process proc;
#ifdef _WIN32
        BOOL success = false;
        PROCESS_INFORMATION procInfo;
        ZeroMemory(&procInfo, sizeof(PROCESS_INFORMATION));

        append_null(false);
        if (StrView(_data, _count).contains_non_ascii_char())
        {
            STARTUPINFOW startInfo;
            ZeroMemory(&startInfo, sizeof(startInfo));
            startInfo.cb = sizeof(startInfo);
            if (opt.stdin_desc) startInfo.hStdInput = *opt.stdin_desc;
            else {
                startInfo.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
                if (startInfo.hStdInput == INVALID_HANDLE_VALUE) log_warning("Could not get STD_INPUT_HANDLE\n");
            }

            if (opt.stdout_desc) startInfo.hStdOutput = *opt.stdout_desc;
            else {
                startInfo.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
                if (startInfo.hStdOutput == INVALID_HANDLE_VALUE) log_warning("Could not get STD_OUTPUT_HANDLE\n");
            }

            if (opt.stderr_desc) startInfo.hStdError = *opt.stderr_desc;
            else {
                startInfo.hStdError = GetStdHandle(STD_ERROR_HANDLE);
                if (startInfo.hStdError == INVALID_HANDLE_VALUE) log_warning("Could not get STD_ERROR_HANDLE\n");
            }
            startInfo.dwFlags = STARTF_USESTDHANDLES;
            success = CreateProcessW(NULL, (wchar_t*) utf8_to_utf16_windows(_data).data, NULL, NULL, TRUE, 0, NULL, NULL, &startInfo, &procInfo);
        } else {
            STARTUPINFOA startInfo;
            ZeroMemory(&startInfo, sizeof(startInfo));
            startInfo.cb = sizeof(startInfo);
            if (opt.stdin_desc) startInfo.hStdInput = *opt.stdin_desc;
            else {
                startInfo.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
                if (startInfo.hStdInput == INVALID_HANDLE_VALUE) log_warning("Could not get STD_INPUT_HANDLE\n");
            }

            if (opt.stdout_desc) startInfo.hStdOutput = *opt.stdout_desc;
            else {
                startInfo.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
                if (startInfo.hStdOutput == INVALID_HANDLE_VALUE) log_warning("Could not get STD_OUTPUT_HANDLE\n");
            }

            if (opt.stderr_desc) startInfo.hStdError = *opt.stderr_desc;
            else {
                startInfo.hStdError = GetStdHandle(STD_ERROR_HANDLE);
                if (startInfo.hStdError == INVALID_HANDLE_VALUE) log_warning("Could not get STD_ERROR_HANDLE\n");
            }
            startInfo.dwFlags = STARTF_USESTDHANDLES;
            success = CreateProcessA(NULL, _data, NULL, NULL, TRUE, 0, NULL, NULL, &startInfo, &procInfo);
        }
        if (!success) {
            report_error("Could not create process \"" SV_FORMAT "\"", (int)_count, _data);
            if (opt.reset_command) reset();
            if (opt.async) opt.async->push(Process(INVALID_PROCESS));
            return Process(INVALID_PROCESS);
        }
        proc = Process(procInfo.hProcess, procInfo.hThread);
    #else
        pid_t cpid = fork();
        if (cpid < 0) {
            report_error("Could not fork child process");
            if (opt.async) opt.async->push(Process());
            return Process();
        }

        if (cpid == 0) {
            if (opt.stdin_desc) {
                if (dup2(*opt.stdin_desc, STDIN_FILENO) < 0) {
                    report_error("Could not setup stdin for child process");
                    exit(EXIT_FAILURE);
                }
            }

            if (opt.stdout_desc) {
                if (dup2(*opt.stdout_desc, STDOUT_FILENO) < 0) {
                    report_error("Could not setup stdout for child process");
                    exit(EXIT_FAILURE);
                }
            }

            if (opt.stderr_desc) {
                if (dup2(*opt.stderr_desc, STDERR_FILENO) < 0) {
                    report_error("Could not setup stderr for child process");
                    exit(EXIT_FAILURE);
                }
            }
            usize size_out;
            StrView data_view(_data, _count);
            Allocator* alloc = get_global_allocator();
            Array<const char*> arr = {alloc};
            do {
                // @TODO i know this is shit, but it works
                auto index = data_view.find_first_until(' ', '"');
                if (index == StrView::INVALID_INDEX) {
                    auto quote_index = data_view.find_first('"');
                    if (quote_index != StrView::INVALID_INDEX) {
                        usize cursor = quote_index + 1;
                        data_view.chop_left(cursor);
                        index = data_view.find_first('"');
                        auto arg = data_view.chop_left(index);
                        data_view.chop_left(1); // skip "
                        arg.trim();
                        if (arg.size > 0)
                            arr.push((const char*)memory_format(*alloc, size_out, SV_FORMAT, SV_ARG(arg)));
                        continue;
                    } else {
                        arr.push((const char*)memory_format(*alloc, size_out, SV_FORMAT, SV_ARG(data_view)));
                        break;
                    }
                }
                auto arg = data_view.chop_left(index);
                data_view.chop_left(1);
                if (arg.size > 0)
                    arr.push((const char*)memory_format(*alloc, size_out, SV_FORMAT, SV_ARG(arg)));
            } while(data_view.size > 0);
            arr.push((const char*)nullptr);

            if (execvp(arr[0], (char * const*) arr.data()) < 0) {
                report_error("Could not exec child process for %s", arr[0]);
                exit(EXIT_FAILURE);
            }
            UNREACHABLE("Cmd::execute");
        }
        proc = cpid;
    #endif // _WIN32

        if (opt.reset_command) reset();
        if (opt.async) opt.async->push(proc);
        else if (opt.wait_command) proc.wait();
        return proc;
    }

    void Cmd::trim()
    {
        if (_count == 0) return;

        auto view = to_string_view();
        _count -= view.trim_right();
        auto left_spaces = view.trim_left();
        memory_copy(_data, _count - left_spaces, _data + left_spaces, _count - left_spaces);
        _count -= left_spaces;
    }

    void Cmd::push_flag_output(FlagsCompiler compiler, bool output_to_obj)
    {
        check_start_build();
        if (compiler == FlagsCompiler::MSVC)
        {
            if (output_to_obj)
                append("/Fo:");
            else
                append("/Fe:");
        }
        else
            append("-o ");
    }

    void Cmd::push_flag_debug(FlagsCompiler compiler)
    {
        check_start_build();
        if (compiler == FlagsCompiler::MSVC) {
            push("/Zi");
            push("/FS"); // /FS is needed because /Zi writes debug info to one shared vc140.pdb
        } else
            push("-g");
    }

    void Cmd::push_flag_optimization(FlagsOptimization optimization, FlagsCompiler compiler)
    {
        check_start_build();
        if (optimization == FlagsOptimization::NONE)
            return;

        if (compiler == FlagsCompiler::MSVC)
            append("/");
        else
            append("-");

        switch(optimization) {
            case FlagsOptimization::BASIC:
                push("O1");
                break;
            case FlagsOptimization::NORMAL:
                push("O2");
                break;
            case FlagsOptimization::SIZE:
                push("Os");
                break;
            case FlagsOptimization::SPEED:
                if (compiler == FlagsCompiler::MSVC)
                    push("O2");
                else
                    push("Ofast");
                break;
            case FlagsOptimization::ALL:
                if (compiler == FlagsCompiler::MSVC)
                    push("O2");
                else
                    push("O3");
                break;
            case FlagsOptimization::NONE:
            case FlagsOptimization::EnumSize:
            default: UNREACHABLE("FlagsOptimization");
        }
    }

    void Cmd::push_flag_warning(FlagsWarning warning, FlagsCompiler compiler)
    {
        check_start_build();
        switch (warning) {
            case FlagsWarning::NORMAL:
            {
                if (compiler == FlagsCompiler::MSVC)
                    push("/W3");
                else
                    push("-Wall");
                break;
            }
            case FlagsWarning::ALL:
            {
                if (compiler == FlagsCompiler::MSVC)
                    push("/W4");
                else
                    push("-Wall");
                break;
            }
            case FlagsWarning::ALL_FATAL:
            {
                if (compiler == FlagsCompiler::MSVC)
                    push("/W4");
                else
                    push("-Wall", "-Wfatal-errors");
                break;
            }
            case FlagsWarning::EXTRA:
            {
                push("-Wall");
                if (compiler != FlagsCompiler::MSVC)
                    push("-Wextra");
                break;
            }
            case FlagsWarning::EXTRA_FATAL:
            {
                push("-Wall");
                if (compiler != FlagsCompiler::MSVC)
                    push("-Wextra", "-Wfatal-errors");
                break;
            }
            case FlagsWarning::VERBOSE:
            {
                push("-Wall");
                if (compiler != FlagsCompiler::MSVC)
                    push("-Wextra", "-Wpedantic");
                break;
            }
            case FlagsWarning::NONE:
            case FlagsWarning::EnumSize: break;
            default: UNREACHABLE("FlagsWarning");
        }
    }

    void Cmd::push_flag_std(FlagsSTD std, bool cpp, FlagsCompiler compiler)
    {
        check_start_build();
        if (std == FlagsSTD::NONE)
            return;

        if (compiler == FlagsCompiler::MSVC)
            append("/std:");
        else
            append("-std=");

        if (cpp)
        {
            switch(std) {
                case FlagsSTD::C99:
                    push("c++98");
                    break;
                case FlagsSTD::C11:
                    push("c++11");
                    break;
                case Sl::FlagsSTD::CPP14:
                    push("c++14");
                    break;
                case FlagsSTD::C17:
                    push("c++17");
                    break;
                case FlagsSTD::CPP20:
                    push("c++20");
                    break;
                case FlagsSTD::CPPLatest:
                    if (compiler == FlagsCompiler::MSVC)
                        push("c++latest");
                    else
                        push("c++20");
                    break;
                case FlagsSTD::C2X:
                    push("c++2c");
                    break;
                case FlagsSTD::NONE:
                case FlagsSTD::EnumSize:
                default: UNREACHABLE("FlagsSTD");
            }
        }
        else
        {
            switch(std) {
                case FlagsSTD::C99:
                    push("c99");
                    break;
                case FlagsSTD::CPP14:
                case FlagsSTD::C11:
                    push("c11");
                    break;
                case FlagsSTD::C17:
                    push("c17");
                    break;
                case FlagsSTD::CPPLatest:
                case FlagsSTD::CPP20:
                case FlagsSTD::C2X:
                    push("c2x");
                    break;
                case FlagsSTD::NONE:
                case FlagsSTD::EnumSize:
                default: UNREACHABLE("FlagsSTD");
            }
        }
    }

    void Cmd::link_common_win_libraries()
    {
        const char* libs[] = {"user32.lib", "kernel32.lib", "gdi32.lib", "advapi32.lib", "shell32.lib"};
        for (auto& lib : libs)
            link_library(lib);
    }

    FlagsCompiler Cmd::get_effective_compiler()
    {
        if (_custom_compiler.size > 0)
            return get_compiler_from_name(_custom_compiler);
        return get_compiler();
    }

    NullStrView Cmd::get_effective_compiler_name()
    {
        if (_custom_compiler.size > 0)
            return _custom_compiler;
        return NullStrView(get_compiler_name(get_effective_compiler(), is_cpp));
    }

    bool Cmd::check_compiler_available()
    {
        const NullStrView compiler_name = get_effective_compiler_name();
        bool available = false;
        {
            ScopedLogger _(logger_muted);
            available = is_command_in_path(compiler_name);
        }
        if (available) return true;

        if (compiler_name.find_first_of_chars("/\\") != StrView::INVALID_INDEX)
            log_error("Compiler \"" SV_FORMAT "\" was not found. Make sure that path to the compiler is valid and it is executable\n", SV_ARG(compiler_name));
        else
            log_error("Compiler \"" SV_FORMAT "\" was not found. Check if \"" SV_FORMAT "\" is in your PATH\n", SV_ARG(compiler_name), SV_ARG(compiler_name));
        return false;
    }

    void Cmd::check_start_build() {
        if (!_build_started) {
            log_error("You must call start_build() first, noob.\n");
            exit(EXIT_FAILURE);
        }
    }

    void Cmd::start_build(ExecutableOptions opt, NullStrView custom_compiler)
    {
        if (_build_started) {
            log_error("You can only call start_build() once\n");
            exit(EXIT_FAILURE);
        }
        _build_started = true;
        reserve(1024);
        this->incremental_build = opt.incremental_build;
        this->is_cpp = opt.is_cpp;
        _custom_compiler = custom_compiler;
        const auto compiler = get_effective_compiler();
        if (custom_compiler.size > 0) {
            push(custom_compiler);
        } else {
            const auto compiler_name = get_compiler_name(compiler, opt.is_cpp);
            push(compiler_name);
        }
        if (compiler == FlagsCompiler::MSVC)
            push("/nologo", "/EHsc");

        if (opt.debug) push_flag_debug(compiler);
        push_flag_warning(opt.warnings, compiler);
        push_flag_optimization(opt.optimize, compiler);
        push_flag_std(opt.std, opt.is_cpp, compiler);
    }

    void Cmd::add_include_path(StrView path)
    {
        check_start_build();
        append("-I", 2);
        append(path.data, path.size);
        append(' ');
        source_paths.push(path);
    }

    void Cmd::add_include_paths(const StrView* paths, usize count)
    {
        for (usize i = 0; i < count; i++)
            add_include_path(paths[i]);
    }

    bool Cmd::include_sources_from_folder(NullStrView folder_path, bool recursive, bool (*filter)(NullStrView name))
    {
        Array<FileEntry> files(get_global_allocator());
        if (!read_folder(folder_path, files))
            return false;

        for (auto& file : files) {
            auto name = file.name;
            if (recursive && file.type == FileType::DIRECTORY && !name.equals(".") && !name.equals("..")) {
                StrBuilder sub_path(get_global_allocator());
                sub_path.append(folder_path);
                if (!folder_path.ends_with("/") && !name.starts_with("/"))
                    sub_path.append('/');
                sub_path.append(name);
                include_sources_from_folder(sub_path.to_null_string_view(), true, filter);
                continue;
            }
            bool include = filter ? filter(name) : (name.ends_with(".cpp") || name.ends_with(".c"));
            if (include) {
                StrBuilder full_path(get_global_allocator());
                full_path.append(folder_path);
                if (!folder_path.ends_with("/") && !name.starts_with("/"))
                    full_path.append('/');
                full_path.append(name);
                add_source_file(full_path.to_null_string_view());
            }
        }
        return true;
    }

    void Cmd::add_cpp_flag(StrView flag)
    {
        custom_flags.push(flag);
    }

    void Cmd::add_linker_flag(StrView flag)
    {
        linker_flags.push(flag);
    }

    void Cmd::add_run_argument(StrView arg)
    {
        custom_arguments.push(arg);
    }

    void Cmd::add_library_path(StrView path)
    {
        link_libraries_paths.push(path);
    }

    void Cmd::add_define(StrView define_str)
    {
        defines.push(define_str);
    }

    void Cmd::add_defines(const StrView* defines_list, usize count)
    {
        for (usize i = 0; i < count; i++)
            add_define(defines_list[i]);
    }

    void Cmd::add_source_file(NullStrView file)
    {
        source_files.push(file);
        const usize dot_index = file.find_last('.');
        ASSERT_TRUE(dot_index != StrView::INVALID_INDEX && dot_index > 0);
        file.size = dot_index;
        StrBuilder source_output(get_global_allocator());
        source_output.append(file);
        source_output.append(".obj");
        source_files_output.push(source_output.to_null_string_view());
    }

    void Cmd::add_source_files(const NullStrView* files, usize count)
    {
        for (usize i = 0; i < count; i++)
            add_source_file(files[i]);
    }

    void Cmd::link_library(StrView lib)
    {
        link_libraries.push(lib);
    }

    void Cmd::link_libraries_batch(const StrView* libs, usize count)
    {
        for (usize i = 0; i < count; i++)
            link_library(libs[i]);
    }

    void Cmd::append_libraries()
    {
        check_start_build();
        const auto compiler = get_effective_compiler();
        for (auto& lib : link_libraries) {
            if (compiler != FlagsCompiler::MSVC)
                append("-l");
            append(lib.data, lib.size);
            append(' ');
        }
    }

    void Cmd::append_libraries_paths()
    {
        check_start_build();
        const auto compiler = get_effective_compiler();
        if (compiler == FlagsCompiler::MSVC) {
            if (link_libraries_paths.count() > 0 && linker_flags.count() < 1)
                append("/link ");
        }
        for (auto& path : link_libraries_paths) {
            if (compiler == FlagsCompiler::MSVC)
                append("/LIBPATH:");
            else
                append("-L");
            append(path.data, path.size);
            append(' ');
        }
    }

    void Cmd::append_defines()
    {
        check_start_build();
        const auto compiler = get_effective_compiler();
        for (auto& define : defines) {
            if (compiler == FlagsCompiler::MSVC)
                append("/D", 2);
            else
                append("-D", 2);
            append(define.data, define.size);
            append(' ');
        }
    }

    void Cmd::append_custom_flags()
    {
        check_start_build();
        for (auto& flag : custom_flags) {
            append(flag);
            append(' ');
        }
    }

    void Cmd::append_linker_flags(FlagsCompiler compiler)
    {
        check_start_build();
        if (compiler == FlagsCompiler::MSVC) {
            if (linker_flags.count() > 0) append("/link ");
        } else {
            if (linker_flags.count() > 0) append("-Wl,");
        }
        for (usize i = 0; i < linker_flags.count(); ++i) {
            auto& flag = linker_flags[i];
            append(flag.data, flag.size);
            if (i + 1 < linker_flags.count()) {
                if (compiler == FlagsCompiler::MSVC)
                    append(' ');
                else
                    append(',');

            }
        }
        if (linker_flags.count() > 0) append(' ');
    }

    void Cmd::output_folder(NullStrView folder)
    {
        folder.trim_right_char('/');
        folder.trim_right_char('\\');
        if (folder.size == 0) folder = NullStrView{".build", 6, true, false};
        _output_folder = folder;
    }

    void Cmd::output_file(NullStrView file, bool contains_ext)
    {
        output_name = file;
        output_contains_ext = contains_ext;
    }

    void Cmd::append_output_name(FlagsCompiler compiler, bool append_flag)
    {
        check_start_build();
        if (output_name.size == 0 || !output_name.data) return;

        if (append_flag)
            push_flag_output(compiler);
        if (output_name.find_first_of_chars("/\\") == StrView::INVALID_INDEX) {
            append("./");
        }
        append(output_name.data, output_name.size);
    #if defined(_WIN32)
        if (!output_contains_ext) {
            append(".exe");
        }
    #endif // !_WIN32
        append(' ');
    }

    bool is_argument_set(StrView expected_arg, int argc, char** argv)
    {
        for (int i = 0; i < argc; ++i) {
            StrView arg = argv[i];
            if (arg == expected_arg)
                return true;
        }
        return false;
    }

    bool read_dependencies(NullStrView depency_path, Array<NullStrView>& depencies_out, NullStrView output_folder, NullStrView custom_compiler)
    {
        const bool path_is_wide = output_folder.is_wide || depency_path.is_wide;
        auto cpp_index = depency_path.is_wide ? depency_path.find_last(EZ_WIDE_BYTES(L".cpp")) : depency_path.find_last(".cpp");
        if (cpp_index == StrView::INVALID_INDEX) {
            cpp_index = depency_path.is_wide ? depency_path.find_last(EZ_WIDE_BYTES(L".c")) : depency_path.find_last(".c");
            if (cpp_index == StrView::INVALID_INDEX) return false;
        }
        depency_path.chop_right(depency_path.size - cpp_index);

        FileHandle depency;
        StrBuilder new_depency_path(get_global_allocator());
        if (output_folder.size > 0) {
            new_depency_path.append(output_folder);
            new_depency_path.append('/');
        }
        new_depency_path.append(depency_path);
        auto compiler = custom_compiler.size > 0 ? get_compiler_from_name(custom_compiler) : get_compiler();
        if (compiler != FlagsCompiler::MSVC) {
            if (path_is_wide) new_depency_path.append(EZ_WIDE_BYTES(L".d"));
            else new_depency_path.append(".d");
            if (!open_file(new_depency_path.to_null_string_view(path_is_wide), depency)) return false;
        } else {
            if (path_is_wide) new_depency_path.append(EZ_WIDE_BYTES(L"_cl.d"));
            else new_depency_path.append("_cl.d");
            if (!open_file(new_depency_path.to_null_string_view(path_is_wide), depency)) return false;
        }
        // return true;
        StrBuilder buffer(get_global_allocator());
        if (!read_entire_file(depency, buffer)) {
            close_file(depency);
            return false;
        }
        close_file(depency);
        auto view = buffer.to_string_view();
        if (compiler == FlagsCompiler::MSVC) {
            StrView rest = view;
            StrView including_marker = "including file:";
            StrView note_marker = "Note:";
            StrBuilder depencies_buffer(get_global_allocator());
            depencies_buffer.reserve(view.size + 1);

            while (rest.size > 0) {
                auto line_end = rest.find_first('\n');
                StrView line = rest;
                if (line_end != StrView::INVALID_INDEX) {
                    line.size = line_end;
                    rest.chop_left(line_end + 1);
                } else {
                    rest.size = 0;
                }

                line.trim_left();
                line.trim_right_char('\r');

                auto depency_view = line;
                auto including = line.find_first(including_marker);
                if (including != StrView::INVALID_INDEX) {
                    depency_view.chop_left(including + including_marker.size);
                } else if (line.starts_with(note_marker)) {
                    depency_view.chop_left(note_marker.size);
                } else {
                    continue;
                }

                depency_view.trim_left();
                depency_view.trim_right();
                if (depency_view.size == 0) continue;

                usize dep_start = depencies_buffer.count();
                depencies_buffer.append(depency_view);
                depencies_buffer.append_null(true);
                depencies_out.push(NullStrView(depencies_buffer.data() + dep_start, depency_view.size, true, false));
            }
            return depencies_buffer.count() > 0 || view.size > 0;
        } else {
            auto start_dep = view.find_first(": ");
            if (start_dep == StrView::INVALID_INDEX)
                return false;
            view.chop_left(start_dep + 2);

            StrBuilder depencies_buffer(get_global_allocator());
            depencies_buffer.reserve(view.size + 1);

            bool skip_first = true;
            usize i = 0;
            auto is_whitespace = [](char c) noexcept { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; };

            while (i < view.size) {
                while (i < view.size && is_whitespace(view.data[i]))
                    ++i;
                if (i >= view.size)
                    break;

                usize token_start = depencies_buffer.count();
                while (i < view.size) {
                    char c = view.data[i];
                    if (is_whitespace(c))
                        break;

                    if (c == '\\') {
                        if (i + 1 < view.size) {
                            char next = view.data[i + 1];
                            if (next == ' ' || next == '\t' || next == '\\') {
                                depencies_buffer.append(next);
                                i += 2;
                                continue;
                            }
                            if (next == '\n' || next == '\r') {
                                i += 2;
                                if (next == '\r' && i < view.size && view.data[i] == '\n')
                                    ++i;
                                break;
                            }
                        }
                    }

                    depencies_buffer.append(c);
                    ++i;
                }

                usize token_size = depencies_buffer.count() - token_start;
                if (token_size > 0) {
                    if (skip_first) {
                        skip_first = false;
                    } else {
                        depencies_buffer.append_null(true);
                        depencies_out.push(NullStrView(depencies_buffer.data() + token_start, token_size, true, false));
                    }
                }
            }
        }
        return true;
    }

    static bool get_file_time_from_path(NullStrView file, FileTimeUnit& time_out)
    {
        if (file.size == 0 || !file.data) return false;

        StrBuilder builder(get_global_allocator());
        bool is_wide = file.is_wide;
        const char* file_path = normalize_path(builder, file, is_wide);

    #if defined(_WIN32)
        WIN32_FILE_ATTRIBUTE_DATA data = {};
        if (is_wide) {
            if (!GetFileAttributesExW(EZBUILD_WIDEN(file_path), GetFileExInfoStandard, &data))
                return false;
        } else {
            if (!GetFileAttributesExA(file_path, GetFileExInfoStandard, &data))
                return false;
        }
        time_out = data.ftLastWriteTime;
        return true;
    #else
        struct stat st;
        if (stat(file_path, &st) != 0) return false;
        time_out = (FileTimeUnit)st.st_mtime;
        return true;
    #endif // !_WIN32
    }

    static bool compare_file_time_with_provided(NullStrView file, FileTimeUnit provided, s32& result_out, HashMap<StrView, FileTimeUnit, StrView::hash>* cache = nullptr)
    {
        if (cache) {
            if (auto* time = cache->get(file)) {
                result_out = compare_file_time(provided, *time);
                return true;
            }
        }

        FileTimeUnit src_time = {};
        if (!get_file_time_from_path(file, src_time)) return false;

        result_out = compare_file_time(provided, src_time);
        if (cache) cache->insert(file, src_time);
        return true;
    }

    Result file_needs_rebuilt_cpp(NullStrView obj, NullStrView src_file, NullStrView output_folder, NullStrView custom_compiler, HashMap<StrView, FileTimeUnit, StrView::hash>* memoization)
    {
        ASSERT(obj.data != nullptr && obj.size > 0, "Provide correct object file path");
        ASSERT(src_file.data != nullptr && src_file.size > 0, "Provide correct source file path");

        ScopedLogger _(logger_muted);

        FileTimeUnit obj_time = {};
        if (!get_file_time_from_path(obj, obj_time))
            return Result::SL_ERROR;

        s32 compare;
        if (!compare_file_time_with_provided(src_file, obj_time, compare))
            return Result::SL_TRUE;
        if (compare < 0)
            return Result::SL_TRUE;

        Array<NullStrView> deps(get_global_allocator());
        if (!read_dependencies(src_file, deps, output_folder, custom_compiler)) return Result::SL_ERROR;

        StrBuilder escaped_dependency(get_global_allocator());
        for (auto& dependency : deps) {
            escaped_dependency.clear();
            do {
                auto index = dependency.find_first("\\ ");
                if (index == NullStrView::INVALID_INDEX) {
                    escaped_dependency.append(dependency.chop_left(dependency.size));
                    break;
                }
                escaped_dependency.append(dependency.chop_left(index));
                escaped_dependency.append(' ');
                dependency.chop_left(2);
            } while(true);
            auto dependency_view = escaped_dependency.to_null_string_view(src_file.is_wide);
            s32 dependency_compare;
            if (!compare_file_time_with_provided(dependency_view, obj_time, dependency_compare, memoization))
                return Result::SL_TRUE;
            if (dependency_compare < 0)
                return Result::SL_TRUE;
        }
        return Result::SL_FALSE;
    }

    static NullStrView strip_cpp_postfix(NullStrView file)
    {
        auto cpp_index = file.is_wide ? file.find_last(EZ_WIDE_BYTES(L".cpp")) : file.find_last(".cpp");
        if (cpp_index == NullStrView::INVALID_INDEX) {
            cpp_index = file.is_wide ? file.find_last(EZ_WIDE_BYTES(L".c")) : file.find_last(".c");
        }
        if (cpp_index != NullStrView::INVALID_INDEX) {
            file.chop_right(file.size - cpp_index);
        }
        return file;
    }

    void Cmd::build_tree_of_folders(NullStrView file)
    {
        LocalArray<StrView> folders(get_global_allocator());
        usize start = 0;
        for (usize i = 0; i <= file.size; ++i) {
            if (i == file.size || file.data[i] == '/' || file.data[i] == 0x5C) {
                if (i > start)
                    folders.push(StrView{file.data + start, i - start});
                start = i + 1;
            }
        }

        StrBuilder tree(get_global_allocator());
        tree.append(this->_output_folder);
        auto folders_count = folders.count();
        if (folders_count < 1) return;
        for (usize i = 0; i < folders_count - 1; ++i) {
            auto folder = folders[i];
            tree.append('/');
            tree.append(folder);
            create_folders(tree.to_null_string_view());
        }
    }

    bool Cmd::check_build_info()
    {
        StrBuilder path_builder(get_global_allocator());
        path_builder.append(_output_folder);
        path_builder.append("/ezbuild_info.txt");
        const auto info_path = path_builder.to_null_string_view();

        StrBuilder content(get_global_allocator());
        {
            ScopedLogger _(logger_muted);
            if (!read_entire_file(info_path, content))
                return false;
        }

        StrView content_view = content.to_string_view();
        usize line_end = content_view.find_first_of_chars("\r\n");
        if (line_end == StrView::INVALID_INDEX) line_end = content_view.size;
        const StrView saved_compiler(content_view.data, line_end);

        const NullStrView compiler_name = get_effective_compiler_name();
        if (saved_compiler == compiler_name)
            return true;

        if (saved_compiler.size > 0)
            log_info("Build folder was built with \"" SV_FORMAT "\" compiler, current one is \"" SV_FORMAT "\", everything will be rebuilt\n",
                     SV_ARG(saved_compiler), SV_ARG(compiler_name));
        return false;
    }

    void Cmd::save_build_info()
    {
        StrBuilder path_builder(get_global_allocator());
        const bool info_is_wide = _output_folder.is_wide;
        path_builder.append(_output_folder);
        if (info_is_wide) path_builder.append(EZ_WIDE_BYTES(L"/ezbuild_info.txt"));
        else path_builder.append("/ezbuild_info.txt");
        const auto info_path = path_builder.to_null_string_view(info_is_wide);

        const NullStrView compiler_name = get_effective_compiler_name();
        StrBuilder content(get_global_allocator());
        content.append(compiler_name.data, compiler_name.size);
        content.append('\n');
        content.append_null(false);
        const auto content_view = content.to_string_view();

        if (!write_to_file(info_path, content_view.data, content_view.size))
            log_warning("Could not save build info file: " SV_FORMAT "\n", SV_ARG(info_path));
    }

    void Cmd::clean_output_folder(NullStrView folder)
    {
        ScopedLogger _(logger_muted);

        Array<FileEntry> files(get_global_allocator());
        if (!read_folder(folder, files))
            return;

        StrBuilder path_builder(get_global_allocator());
        for (auto& entry : files) {
            path_builder.clear();
            path_builder.append(folder);
            if (folder.is_wide) path_builder.append(EZ_WIDE_BYTES(L"/"));
            else path_builder.append('/');
            path_builder.append(entry.name);
            const auto entry_path = path_builder.to_null_string_view(entry.name.is_wide || folder.is_wide);

            if (entry.type == FileType::DIRECTORY) {
                clean_output_folder(entry_path);
                delete_folder(entry_path);
            } else {
                delete_file(entry_path);
            }
        }
        files.cleanup();
    }

    bool Cmd::end_build(bool run, bool force_rebuilt)
    {
        if (!_build_started) {
            log_error("You must call start_build() first\n");
            exit(EXIT_FAILURE);
        }
        const auto compiler = get_effective_compiler();
        bool result = false;
        bool needs_to_rebuilt = false;
        if (source_files.count() < 1) {
            log_error("No source files were provided. Use add_source_file() to add some.\n");
            ASSERT_DEBUG(source_files.count() >= 1);
            return false;
        }

        if (incremental_build) {
            ASSERT_TRUE(source_files.count() == source_files_output.count());
            if (!create_folders(this->_output_folder))
                return false;
            const bool build_info_valid = check_build_info();
            if (!build_info_valid) {
                clean_output_folder(this->_output_folder);
                force_rebuilt = true;
            }
            append_custom_flags();
            append_defines();
            { // Check if executable file exist
                StrBuilder output_full_name(get_global_allocator());
                output_full_name.append(output_name.data, output_name.size);
                #if defined(_WIN32)
                    if (!output_contains_ext) {
                        if (output_name.is_wide) output_full_name.append(EZ_WIDE_BYTES(L".exe"));
                        else output_full_name.append(".exe");
                    }
                #endif // !_WIN32
                if (!is_file_exists(output_full_name.to_null_string_view(output_name.is_wide)))
                    force_rebuilt = true;
            }

            Processes procs = {};
            const auto max_procs = max_concurrent_processes == 0 ? get_system_info().number_of_processors : (usize)max_concurrent_processes;
            StrBuilder output_file_object(get_global_allocator());

            HashMapOptions opt{};
            opt.allocator = get_global_allocator();
            HashMap<StrView, FileTimeUnit, StrView::hash> memoization(opt);

            const auto mark = this->_count;
            for (auto& file : source_files) {
                // Create dependency
                build_tree_of_folders(file);
                const bool obj_is_wide = _output_folder.is_wide || file.is_wide;
                output_file_object.clear();
                output_file_object.append(_output_folder);
                if (obj_is_wide) output_file_object.append(EZ_WIDE_BYTES(L"/"));
                else output_file_object.append('/');
                output_file_object.append(strip_cpp_postfix(file));
                if (compiler == FlagsCompiler::MSVC) {
                    if (obj_is_wide) output_file_object.append(EZ_WIDE_BYTES(L"_cl.d"));
                    else output_file_object.append("_cl.d");
                } else {
                    if (obj_is_wide) output_file_object.append(EZ_WIDE_BYTES(L".d"));
                    else output_file_object.append(".d");
                }
                const auto dependency_path = output_file_object.to_null_string_view(obj_is_wide);
                bool need_to_recreate_dependency_file = true;
                {
                    ScopedLogger _(logger_muted);
                    if (is_file_exists(dependency_path)) {
                        FileHandle dependency_file;
                        if (open_file(dependency_path, dependency_file)) {
                            FileTime dependency_time;
                            if (get_file_time(dependency_file, dependency_time)) {
                                usize file_size;
                                get_file_size(dependency_file, file_size);
                                s32 compare;
                                if (compare_file_time_with_provided(file, dependency_time.last_write_time, compare)) {
                                    if (compare > 0 && file_size > 0) need_to_recreate_dependency_file = false;
                                }
                            }
                            close_file(dependency_file);
                        }
                    }
                }
                if (force_rebuilt || need_to_recreate_dependency_file) {
                    FileHandle dependency_file;
                    if (!create_file(dependency_path, dependency_file)) return false;

                    CmdOptions options = {};
                    options.reset_command = false;
                    options.stdout_desc = &dependency_file;
                    if (compiler == FlagsCompiler::MSVC) {
                        // MSVC will generate obj file, even we asking it not to do that
                        // so we will redirect it to trash (where it belongs).
                        append("/c /showIncludes /Fo:");
                        append(_output_folder);
                        append("/.trash.obj ");
                    } else
                        append("-MM ");
                    append(file.data, file.size);
                    bool dependencies_ok = false;
                    {
                        ScopedLogMinLevel silence(LOG_DISABLE);
                        dependencies_ok = execute(options).wait();
                        close_file(dependency_file);
                        if (!dependencies_ok) delete_file(dependency_path);
                    }
                    if (!dependencies_ok) {
                        check_compiler_available();
                        log_error("Failed to get dependencies of file: \"" SV_FORMAT "\"\n", SV_ARG(file));
                        return false;
                    }
                }
                this->_count = mark;
                // Check and rebuild C/C++ file if needed
                output_file_object.clear();
                output_file_object.append(_output_folder);
                output_file_object.append('/');
                output_file_object.append(file.data, file.size);
                output_file_object.append(".obj");
                const auto output_file_object_path = output_file_object.to_null_string_view(obj_is_wide);
                if (force_rebuilt || file_needs_rebuilt_cpp(output_file_object_path, file, _output_folder, _custom_compiler, &memoization) != Result::SL_FALSE)
                {
                    if (compiler == FlagsCompiler::MSVC)
                        append("/c ");
                    else
                        append("-c ");
                    append(file.data, file.size);
                    needs_to_rebuilt = true;
                    log_info("Rebuilding: " SV_FORMAT "\n", SV_ARG(file));
                    append(' ');
                    push_flag_output(compiler, true);
                    append(output_file_object_path);
                    append_null(false);
                    CmdOptions options = {};
                    options.reset_command = false;
                    options.async = &procs;
                    if (!procs.reap_finished()) {
                        check_compiler_available();
                        return false;
                    }
                    if (procs.count() >= max_procs) {
                        if (!procs.wait_any()) {
                            check_compiler_available();
                            return false;
                        }
                    }
                    execute(options);
                }
                this->_count = mark;
            }
            if (!procs.wait_all()) {
                check_compiler_available();
                return false;
            }
            if (needs_to_rebuilt) {
                append_custom_flags();
                append_output_name(compiler);
                for (auto& file : source_files) {
                    append(this->_output_folder);
                    append('/');
                    append(file.data, file.size);
                    append(".obj");
                    append(' ');
                }
                append_linker_flags(compiler);
                append_libraries_paths();
                append_libraries();
                log_info("Linking executable...\n");
                result = execute().wait();
                if (!result) check_compiler_available();
            } else {
                _count = 0;
                result = true;
                log_info("Everything is up to date\n");
            }
            if (result && (!build_info_valid || needs_to_rebuilt))
                save_build_info();
        }
        else {
            append_custom_flags();
            append_defines();
            append_output_name(compiler);
            for (auto& file : source_files) {
                append(file.data, file.size);
                append(' ');
            }
            append_linker_flags(compiler);
            append_libraries_paths();
            append_libraries();
            log_info("Linking executable...\n");
            result = execute().wait();
            if (!result) check_compiler_available();
        }
        if (result && run) {
            _count = 0;
            append_output_name(compiler, false);
            log_info("Running: " SB_FORMAT "\n", (int)_count, _data);
            for (auto& arg : custom_arguments) {
                append(arg);
                append(' ');
            }
            trim();
            CmdOptions opt;
            opt.print_command = false;
            result = execute(opt).wait();
        }
        clear();
        return result;
    }

    void Cmd::reset()
    {
        _count = 0;
    }

    void Cmd::clear()
    {
        reset();
        source_paths.set_count(0);
        source_files.set_count(0);
        source_files_output.set_count(0);
        link_libraries.set_count(0);
        link_libraries_paths.set_count(0);
        linker_flags.set_count(0);
        custom_flags.set_count(0);
        custom_arguments.set_count(0);
        defines.set_count(0);
        _build_started = false;
        output_contains_ext = false;
        incremental_build = true;
        output_name = {"a", 1, true, false};
        _output_folder = {".build", 6, true, false};
        max_concurrent_processes = 0;
        _custom_compiler = "";
        is_cpp = true;
    }

    void Cmd::print()
    {
        log_info("CMD: " SV_FORMAT "\n", static_cast<int>(_count), _data);
    }

    FlagsCompiler get_compiler()
    {
        #if defined(__clang__)
            return FlagsCompiler::CLANG;
        #elif defined(__GNUC__)
            return FlagsCompiler::GCC;
        #elif defined(_MSC_VER)
            return FlagsCompiler::MSVC;
        #else
            return FlagsCompiler::UNKNOWN;
        #endif
    }

    FlagsCompiler get_compiler_from_name(NullStrView compiler_name)
    {
        if (compiler_name.ends_with("cl.exe") ||
            (compiler_name.is_wide && compiler_name.ends_with(EZ_WIDE_BYTES(L"cl.exe"))) ||
            compiler_name == "cl")
            return FlagsCompiler::MSVC;

        if (compiler_name.ends_with("clang++") ||
            (compiler_name.is_wide && compiler_name.ends_with(EZ_WIDE_BYTES(L"clang++"))) ||
            compiler_name.ends_with("clang") ||
            (compiler_name.is_wide && compiler_name.ends_with(EZ_WIDE_BYTES(L"clang"))))
            return FlagsCompiler::CLANG;

        if (compiler_name.ends_with("g++") ||
            (compiler_name.is_wide && compiler_name.ends_with(EZ_WIDE_BYTES(L"g++"))) ||
            compiler_name.ends_with("gcc") ||
            (compiler_name.is_wide && compiler_name.ends_with(EZ_WIDE_BYTES(L"gcc"))))
            return FlagsCompiler::GCC;

        return FlagsCompiler::UNKNOWN;
    }

    const char* get_compiler_name(FlagsCompiler compiler, bool is_cpp)
    {
        static_assert((int)FlagsCompiler::EnumSize == 4, "Unhandled FlagsCompiler type");
        switch(compiler)
        {
            case FlagsCompiler::CLANG:
            {
                if (is_cpp)
                    return "clang++";
                return "clang";
            }
            case FlagsCompiler::GCC:
            {
                if (is_cpp)
                    return "g++";
                return "gcc";
            }
            case FlagsCompiler::MSVC:
            {
                return "cl";
            }
            case FlagsCompiler::UNKNOWN:
            {
                return "cc";
            }
            case FlagsCompiler::EnumSize:
            default: UNREACHABLE("get_compiler_name");
        }
    }

    bool is_command_in_path(NullStrView command_name)
    {
        if (command_name.size == 0 || !command_name.data) return false;

        StrBuilder builder(get_global_allocator());
        bool is_wide = command_name.is_wide;
        const char* command = normalize_path(builder, command_name, is_wide);

    #ifdef _WIN32
        // SearchPath() reports ERROR_INVALID_PARAMETER for commands which do launch, so the real
        // launcher (CreateProcess) is probed instead and the created process is killed right away
        usize command_size = is_wide ? memory_wstrlen(EZBUILD_WIDEN(command)) : memory_strlen(command);
        command_size += is_wide ? sizeof(wchar_t) : 1; // terminating null
        char* command_line = (char*)get_global_allocator()->allocate(command_size);
        memory_copy(command_line, command_size, command, command_size);

        PROCESS_INFORMATION proc_info;
        ZeroMemory(&proc_info, sizeof(proc_info));
        bool created = false;
        if (is_wide) {
            STARTUPINFOW start_info;
            ZeroMemory(&start_info, sizeof(start_info));
            start_info.cb = sizeof(start_info);
            created = CreateProcessW(NULL, (wchar_t*)command_line, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &start_info, &proc_info);
        } else {
            STARTUPINFOA start_info;
            ZeroMemory(&start_info, sizeof(start_info));
            start_info.cb = sizeof(start_info);
            created = CreateProcessA(NULL, command_line, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &start_info, &proc_info);
        }
        if (!created) return false;

        TerminateProcess(proc_info.hProcess, 0);
        CloseHandle(proc_info.hProcess);
        CloseHandle(proc_info.hThread);
        return true;
    #else
        // execvp behaviour: if command contains '/', it is used as a path directly, otherwise PATH is searched
        if (strchr(command, '/') != nullptr)
            return access(command, X_OK) == 0;

        const char* path_env = getenv("PATH");
        if (path_env == nullptr) return false;

        const usize command_size = memory_strlen(command);
        StrView path_value = path_env;
        StrBuilder candidate_path(get_global_allocator());
        while (path_value.size > 0) {
            auto separator = path_value.find_first(':');
            StrView folder = path_value;
            if (separator != StrView::INVALID_INDEX) {
                folder.size = separator;
                path_value.chop_left(separator + 1);
            } else {
                path_value.size = 0;
            }

            candidate_path.clear();
            if (folder.size == 0) candidate_path.append(".", 1); // Empty PATH entry means current directory
            else candidate_path.append(folder.data, folder.size);
            candidate_path.append("/", 1);
            candidate_path.append(command, command_size);
            auto candidate_view = candidate_path.to_null_string_view();

            if (access(candidate_view.data, X_OK) == 0) return true;
        }
        return false;
    #endif // !_WIN32
    }

    FlagsSystem get_system()
    {
    #if defined(_WIN32) || defined(_WIN64)
        return FlagsSystem::WINDOWS;
    #elif defined(__ANDROID__)
        return FlagsSystem::ANDROID;
    #elif defined(__APPLE__)
        return FlagsSystem::MACOS;
    #elif defined(__linux__)
        return FlagsSystem::LINUX;
    #elif defined(__FreeBSD__) || defined(__DragonFly__) || defined(__NetBSD__) || defined(__OpenBSD__)
        return FlagsSystem::BSD;
    #else
        return FlagsSystem::UNKNOWN;
    #endif
    }

    const char* get_system_name(FlagsSystem system)
    {
        static_assert((int)FlagsSystem::EnumSize == 6, "Unhandled FlagsSystem type");
        switch(system)
        {
            case FlagsSystem::WINDOWS: return "Windows";
            case FlagsSystem::MACOS:   return "MacOS";
            case FlagsSystem::LINUX:   return "Linux";
            case FlagsSystem::BSD:     return "BSD";
            case FlagsSystem::ANDROID: return "Android";
            case FlagsSystem::UNKNOWN: return "Unknown";
            case FlagsSystem::EnumSize:
            default: UNREACHABLE("get_system_name");
        }
    }

    usize get_last_error_code()
    {
        #if defined(_WIN32)
            return GetLastError();
        #else
            return errno;
        #endif // _WIN32
    }

    const char* get_error_message()
    {
        const auto error_code = get_last_error_code();
    #if defined(_WIN32)
        static char error_msg[EZBUILD_ERROR_MESSAGE_SIZE] = {0};
        if (error_code == 0) {
            log_error("Could not get error message\n");
            return nullptr;
        } else {
            auto msgSize = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                                           NULL,
                                           (DWORD)error_code,
                                           MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US),
                                           (LPSTR) &error_msg,
                                           EZBUILD_ERROR_MESSAGE_SIZE - 1,
                                           NULL);
            if (msgSize == 0) {
                log_error("Could not format error message\n");
                return nullptr;
            }
            return (const char*)error_msg;
        }
    #else
        return (const char*) strerror(error_code);
    #endif // !_WIN32
    }

    const char* FileEntry::get_type_name() const
    {
        static_assert((int)FileType::EnumSize == 4, "Unhandled FileEntry type");
        switch(type)
        {
            case FileType::NORMAL: return "File";
            case FileType::DIRECTORY: return "Directory";
            case FileType::SYMLINK: return "Symlink";
            case FileType::OTHER: return "Other";
            case FileType::EnumSize:
            default: return "Unknown";
        }
    }

    bool was_script_rebuilt(int argc, char** argv)
    {
        if (argv == nullptr) return false;

        return is_argument_set("EZBUILD_REBUILT", argc, argv);
    }

    void rebuild_itself_args(bool force, ExecutableOptions options, int argc, char **argv, const char *source_path, ...)
    {
        ASSERT_TRUE(argc > 0);
        const auto system = get_system();
        LocalArray<StrView> saved_args(get_global_allocator());
        for (int i = 1; i < argc; ++i)
        {
            saved_args.push(argv[i]);
            if (saved_args.last().equals("force")) {
                saved_args.set_count(saved_args.count() - 1);
                force = true;
            }
        }

        LocalArray<NullStrView> source_paths(get_global_allocator());
        source_paths.push(source_path);

        NullStrView executable_name(argv[0]);

        NullStrView exe_ext = ".exe";
        if (system == FlagsSystem::WINDOWS && !executable_name.ends_with(exe_ext)) {
            StrBuilder new_str(get_global_allocator());
            new_str.reserve(executable_name.size + exe_ext.size);
            new_str.append(executable_name);
            new_str.append(exe_ext);
            auto* exec = new_str.to_cstring_alloc();
            executable_name = NullStrView(exec, new_str.count(), true, false);
        }

        va_list args;
        va_start(args, source_path);
        for (;;) {
            const char *path = va_arg(args, const char*);
            if (path == NULL) break;
            source_paths.push(path);
        }
        va_end(args);

    #if !defined(EZBUILD_DONT_SET_CONSOLE) && defined(_WIN32)
        SetConsoleOutputCP(CP_UTF8);
    #endif // !EZBUILD_DONT_SET_CONSOLE && _WIN32

        auto needs_rebuilt_executable = file_needs_rebuilt(executable_name, source_paths);
        if (!force && needs_rebuilt_executable == Result::SL_FALSE) {
            source_paths.cleanup();
            temp_reset();
            return;
        }
        if (needs_rebuilt_executable == Result::SL_ERROR) {
            report_error("Error happened when checking dependencies, make sure you running build script at his created path");
        }

        StrBuilder old_binary_path_builder(get_global_allocator());
        old_binary_path_builder.append(executable_name.data, executable_name.size);
        old_binary_path_builder.append(".old");
        auto old_executable_name = old_binary_path_builder.to_null_string_view();

        if (!rename_file(executable_name, old_executable_name)) {
            exit(EXIT_FAILURE);
        }

        options.is_cpp = true;
        options.incremental_build = false;
        Cmd cmd = {};
    #ifdef EZBUILD_DEBUG
        options.debug = true;
        #ifdef _WIN32
            const auto compiler = get_compiler();
            if (compiler == FlagsCompiler::MSVC) {
                cmd.add_cpp_flag("/MTd");
            } else {
                cmd.add_define("_DEBUG");
                cmd.link_library("msvcrtd.lib");
                cmd.add_linker_flag("/NODEFAULTLIB:libcmt");
                cmd.add_linker_flag("/INCREMENTAL:NO");
            }
        #else
            cmd.add_define("_DEBUG");
        #endif // _WIN32
    #else
        // Hide the trace of the old process, but keep its errors
        ScopedLogMinLevel _(LOG_ERROR);
    #endif
        cmd.start_build(options);
        cmd.add_source_file(source_path);
        cmd.output_file(executable_name, true);
        for (auto& arg : saved_args) {
            cmd.add_run_argument(arg);
        }
        cmd.add_run_argument("EZBUILD_REBUILT");
        bool run = true;
        if (!cmd.end_build(run)) {
            rename_file(old_executable_name, executable_name);
            exit(EXIT_FAILURE);
        }
        if (system != FlagsSystem::WINDOWS)
            delete_file(old_executable_name);
        exit(EXIT_SUCCESS);
    }
} // namespace Sl

#undef EZBUILD_WIDEN
#undef EZBUILD_WIDEN
#endif // EZBUILD_IMPLEMENTATION
