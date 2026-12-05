#include "../ezbuild.hpp"
#include "Test.hpp"

using namespace Sl;

namespace {
    TestCase* _tests = nullptr;

    void delete_folder_recursive(StrView folder);

    void delete_folder_recursive(StrView folder)
    {
        ScopedLogger mute(logger_muted);
        Array<FileEntry> files(get_global_allocator());
        if (!read_folder(folder, files))
            return;

        for (usize i = 0; i < files.count(); ++i) {
            FileEntry& entry = files[i];
            StrBuilder full(get_global_allocator());
            full.append(folder.data, folder.size);
            full.append('/');
            full.append(entry.name.data, entry.name.size);
            full.append_null(false);

            StrView path = full.to_string_view(true);
            if (entry.type == FileType::DIRECTORY)
                delete_folder_recursive(path);
            else
                delete_file(path);

            full.cleanup();
        }

        files.cleanup();
        delete_folder(folder);
    }

    void reset_test_create_folders_root()
    {
        delete_folder_recursive(StrView("test_create_folders"));
    }

    struct TestFolderGuard
    {
        TestFolderGuard() { reset_test_create_folders_root(); }
        ~TestFolderGuard() { reset_test_create_folders_root(); }
    };

    bool folder_exists_for_test(StrView path)
    {
        ScopedLogger mute(logger_muted);
        Array<FileEntry> files(get_global_allocator());
        bool exists = read_folder(path, files);
        files.cleanup();
        return exists;
    }

    struct TestFolderRootGuard
    {
        const char* root;

        TestFolderRootGuard(const char* r)
            : root(r)
        {
            delete_folder_recursive(StrView(root));
        }

        ~TestFolderRootGuard()
        {
            delete_folder_recursive(StrView(root));
        }
    };

    struct TestFileGuard
    {
        const char* name;

        TestFileGuard(const char* n)
            : name(n)
        {
            ScopedLogger mute(logger_muted);
            delete_file(StrView(name));
        }

        ~TestFileGuard()
        {
            ScopedLogger mute(logger_muted);
            delete_file(StrView(name));
        }
    };

    bool file_contains_for_test(StrView path, StrView expected)
    {
        ScopedLogger mute(logger_muted);
        StrBuilder buffer(get_global_allocator());
        bool ok = read_entire_file(path, buffer);
        bool found = ok && buffer.to_string_view().contains(expected);
        buffer.cleanup();
        return found;
    }

    StrView finalize_cmd_command(Cmd& cmd)
    {
        cmd.trim();
        cmd.append_null(false);
        return cmd.to_string_view(true);
    }

#ifdef _WIN32
    bool set_file_write_time(StrView path, FileTimeUnit write_time)
    {
        ScopedLogger mute(logger_muted);
        FileHandle handle = INVALID_FILE_HANDLE;
        if (!open_file(path, handle, FlagsFile::FILE_OPEN_READ_WRITE))
            return false;

        FileTime times = {};
        times.creation_time = write_time;
        times.last_access_time = write_time;
        times.last_write_time = write_time;

        bool result = SetFileTime(handle, &times.creation_time, &times.last_access_time, &times.last_write_time) != 0;
        close_file(handle);
        return result;
    }
#endif // _WIN32
}

TEST(test_ezbuild_create_folders_empty_and_separator_paths) {
    TestFolderGuard guard;

    TEST_ASSERT(!create_folder(StrView("")));
    TEST_ASSERT(create_folders(StrView("")));
    TEST_ASSERT(create_folders(StrView("/")));
    TEST_ASSERT(create_folders(StrView("//")));
    TEST_ASSERT(create_folders(StrView(""), true));
    TEST_ASSERT(create_folders(StrView("/"), true));

    return true;
}

TEST(test_ezbuild_create_folder_single_and_existing) {
    TestFolderGuard guard;

    auto root = StrView("test_create_folders");
    TEST_ASSERT(create_folder(root));
    TEST_ASSERT(folder_exists_for_test(root));
    TEST_ASSERT(create_folder(root));

    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!create_folder(root, true));
    }

    return true;
}

TEST(test_ezbuild_create_folders_nested_slashes) {
    TestFolderGuard guard;

    auto path = StrView("test_create_folders/a/b/c");
    TEST_ASSERT(create_folders(path));
    TEST_ASSERT(folder_exists_for_test(path));
    TEST_ASSERT(folder_exists_for_test(StrView("test_create_folders/a/b")));
    TEST_ASSERT(folder_exists_for_test(StrView("test_create_folders/a")));
    TEST_ASSERT(folder_exists_for_test(StrView("test_create_folders")));

    return true;
}

TEST(test_ezbuild_create_folders_trailing_slashes) {
    TestFolderGuard guard;

    TEST_ASSERT(create_folders(StrView("test_create_folders/trailing//")));
    TEST_ASSERT(folder_exists_for_test(StrView("test_create_folders/trailing")));

    TEST_ASSERT(create_folders(StrView("test_create_folders/trailing2/")));
    TEST_ASSERT(folder_exists_for_test(StrView("test_create_folders/trailing2")));

    return true;
}

TEST(test_ezbuild_create_folders_multiple_internal_slashes) {
    TestFolderGuard guard;

    TEST_ASSERT(create_folders(StrView("test_create_folders//multi//nested")));
    TEST_ASSERT(folder_exists_for_test(StrView("test_create_folders/multi/nested")));
    TEST_ASSERT(folder_exists_for_test(StrView("test_create_folders/multi")));

    return true;
}

TEST(test_ezbuild_create_folders_return_error_if_any_folder_exist) {
    TestFolderGuard guard;

    auto path = StrView("test_create_folders/return_error/missing/a/b");
    TEST_ASSERT(create_folders(path, true));
    TEST_ASSERT(folder_exists_for_test(path));

    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!create_folders(path, true));
    }

    auto leaf = StrView("test_create_folders/return_error/missing/c");
    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!create_folders(leaf, true));
    }
    TEST_ASSERT(!folder_exists_for_test(leaf));

    return true;
}

TEST(test_ezbuild_create_folder_does_not_create_parents) {
    TestFolderGuard guard;

    auto path = StrView("test_create_folders/no_parents/a/b");
    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!create_folder(path));
    }
    TEST_ASSERT(!folder_exists_for_test(StrView("test_create_folders/no_parents")));

    TEST_ASSERT(create_folders(path));
    TEST_ASSERT(folder_exists_for_test(path));

    return true;
}

TEST(test_ezbuild_create_folders_return_error_when_parent_exists) {
    TestFolderGuard guard;

    auto parent = StrView("test_create_folders/parent_only");
    TEST_ASSERT(create_folders(parent));

    auto leaf = StrView("test_create_folders/parent_only/leaf");
    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!create_folders(leaf, true));
    }
    TEST_ASSERT(!folder_exists_for_test(leaf));

    return true;
}

TEST(test_ezbuild_create_folders_stops_at_existing_file) {
    TestFolderGuard guard;

    auto root = StrView("test_create_folders");
    TEST_ASSERT(create_folder(root));

    auto file_path = StrView("test_create_folders/obstacle");
    FileHandle handle = INVALID_FILE_HANDLE;
    TEST_ASSERT(create_file(file_path, handle));
    TEST_ASSERT(close_file(handle));

    auto leaf = StrView("test_create_folders/obstacle/child");
    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!create_folders(leaf));
    }
    TEST_ASSERT(!folder_exists_for_test(leaf));

    return true;
}

#ifdef _WIN32
TEST(test_ezbuild_create_folders_backslash_and_mixed) {
    TestFolderGuard guard;

    {
        StrBuilder path(get_global_allocator());
        path.append(StrView("test_create_folders"));
        path.append(0x5C);
        path.append(StrView("backslash"));
        path.append(0x5C);
        path.append(StrView("a"));
        path.append(0x5C);
        path.append(StrView("b"));
        path.append_null(false);

        TEST_ASSERT(create_folders(path.to_string_view(true)));
        TEST_ASSERT(folder_exists_for_test(StrView("test_create_folders/backslash/a/b")));
        path.cleanup();
    }

    {
        StrBuilder path(get_global_allocator());
        path.append(StrView("test_create_folders"));
        path.append(0x5C);
        path.append(StrView("mixed"));
        path.append('/');
        path.append(StrView("x"));
        path.append(0x5C);
        path.append(StrView("y"));
        path.append_null(false);

        TEST_ASSERT(create_folders(path.to_string_view(true)));
        TEST_ASSERT(folder_exists_for_test(StrView("test_create_folders/mixed/x/y")));
        path.cleanup();
    }

    return true;
}
#endif

TEST(test_ezbuild_read_folder_empty_and_missing) {
    TestFolderRootGuard guard("ezbuild_read_folder_missing");

    Array<FileEntry> files(get_global_allocator());
    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!read_folder(StrView(""), files));
        files.cleanup();
    }

    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!read_folder(StrView("ezbuild_read_folder_missing"), files));
        files.cleanup();
    }

    return true;
}

TEST(test_ezbuild_delete_folder_empty_and_missing) {
    TestFolderRootGuard guard("ezbuild_delete_missing_folder");

    ScopedLogger mute(logger_muted);
    TEST_ASSERT(!delete_folder(StrView("")));
    TEST_ASSERT(!delete_folder(StrView("ezbuild_delete_missing_folder")));

    return true;
}

TEST(test_ezbuild_delete_file_empty_and_missing) {
    TestFileGuard guard("ezbuild_delete_missing_file.txt");

    ScopedLogger mute(logger_muted);
    TEST_ASSERT(!delete_file(StrView("")));
    TEST_ASSERT(!delete_file(StrView("ezbuild_delete_missing_file.txt")));

    return true;
}

TEST(test_ezbuild_write_to_file_empty_size) {
    TestFileGuard guard("ezbuild_write_empty.txt");
    auto path = StrView("ezbuild_write_empty.txt");

    TEST_ASSERT(write_to_file(path, nullptr, 0));

    FileHandle handle = INVALID_FILE_HANDLE;
    TEST_ASSERT(open_file(path, handle));

    usize file_size = 999;
    TEST_ASSERT(get_file_size(handle, file_size));
    TEST_ASSERT(file_size == 0);

    TEST_ASSERT(close_file(handle));
    return true;
}

TEST(test_ezbuild_cmd_output_folder_empty_falls_back_to_default) {
    Cmd cmd = {};
    cmd.output_folder(StrView(""));
    TEST_ASSERT(cmd._output_folder.equals(StrView(".build")));

    cmd.output_folder(StrView("test_cmd_empty/"));
    TEST_ASSERT(cmd._output_folder.equals(StrView("test_cmd_empty")));

    return true;
}

TEST(test_ezbuild_cmd_build_tree_of_folders) {
    TestFolderRootGuard guard("test_cmd_tree");

    Cmd cmd = {};
    cmd.output_folder(StrView("test_cmd_tree"));
    cmd.build_tree_of_folders(StrView("a/b/c.cpp"));

    TEST_ASSERT(folder_exists_for_test(StrView("test_cmd_tree/a/b")));
    TEST_ASSERT(folder_exists_for_test(StrView("test_cmd_tree/a")));
    TEST_ASSERT(!folder_exists_for_test(StrView("test_cmd_tree/a/b/c.cpp")));

    return true;
}

#ifdef _WIN32
TEST(test_ezbuild_cmd_build_tree_of_folders_backslash) {
    TestFolderRootGuard guard("test_cmd_tree");

    {
        StrBuilder path(get_global_allocator());
        path.append(StrView("a"));
        path.append(0x5C);
        path.append(StrView("b"));
        path.append(0x5C);
        path.append(StrView("c.cpp"));
        path.append_null(false);

        Cmd cmd = {};
        cmd.output_folder(StrView("test_cmd_tree"));
        cmd.build_tree_of_folders(path.to_string_view(true));

        TEST_ASSERT(folder_exists_for_test(StrView("test_cmd_tree/a/b")));
        path.cleanup();
    }

    {
        StrBuilder path(get_global_allocator());
        path.append(StrView("a"));
        path.append(0x5C);
        path.append(StrView("b"));
        path.append('/');
        path.append(StrView("c.cpp"));
        path.append_null(false);

        Cmd cmd = {};
        cmd.output_folder(StrView("test_cmd_tree"));
        cmd.build_tree_of_folders(path.to_string_view(true));

        TEST_ASSERT(folder_exists_for_test(StrView("test_cmd_tree/a/b")));
        path.cleanup();
    }

    return true;
}
#endif

TEST(test_ezbuild_cmd_append_defines_compiler_specific) {
    Cmd msvc_cmd = {};
    msvc_cmd.start_build(ExecutableOptions{}, "cl.exe");
    msvc_cmd.add_define(StrView("TEST_DEFINE"));
    msvc_cmd.append_defines();
    msvc_cmd.trim();
    msvc_cmd.append_null(false);

    auto msvc_view = msvc_cmd.to_string_view(true);
    TEST_ASSERT(msvc_view.contains(StrView("/DTEST_DEFINE")));
    TEST_ASSERT(!msvc_view.contains(StrView("-DTEST_DEFINE")));

    Cmd clang_cmd = {};
    clang_cmd.start_build(ExecutableOptions{}, "clang++");
    clang_cmd.add_define(StrView("TEST_DEFINE"));
    clang_cmd.append_defines();
    clang_cmd.trim();
    clang_cmd.append_null(false);

    auto clang_view = clang_cmd.to_string_view(true);
    TEST_ASSERT(clang_view.contains(StrView("-DTEST_DEFINE")));

    return true;
}

TEST(test_ezbuild_is_file_exists_empty_returns_false) {
    ScopedLogger mute(logger_muted);
    TEST_ASSERT(!is_file_exists(StrView("")));
    return true;
}

TEST(test_ezbuild_is_file_exists_existing_and_missing) {
    TestFileGuard exists_guard("ezbuild_exists.txt");
    auto exists = StrView("ezbuild_exists.txt");
    TEST_ASSERT(write_to_file(exists, "hello", 5));
    TEST_ASSERT(is_file_exists(exists));

    TestFileGuard missing_guard("ezbuild_missing.txt");
    auto missing = StrView("ezbuild_missing.txt");
    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!is_file_exists(missing));
    }

    return true;
}

TEST(test_ezbuild_create_file_parent_missing_fails) {
    TestFolderRootGuard guard("ezbuild_missing_parent");
    FileHandle handle = INVALID_FILE_HANDLE;

    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!create_file(StrView("ezbuild_missing_parent/file.txt"), handle, false, FlagsFile::FILE_OPEN_WRITE));
    }

    return true;
}

TEST(test_ezbuild_create_file_existing_default_overwrites) {
    TestFileGuard guard("ezbuild_create_overwrite.txt");
    auto path = StrView("ezbuild_create_overwrite.txt");

    TEST_ASSERT(write_to_file(path, "old-long", 8));

    FileHandle handle = INVALID_FILE_HANDLE;
    TEST_ASSERT(create_file(path, handle));
    TEST_ASSERT(write_to_file(handle, "new", 3));
    TEST_ASSERT(close_file(handle));

    TEST_ASSERT(file_contains_for_test(path, StrView("new")));
    return true;
}

TEST(test_ezbuild_create_file_return_error_if_exist_preserves_file) {
    TestFileGuard guard("ezbuild_create_return_error.txt");
    auto path = StrView("ezbuild_create_return_error.txt");

    TEST_ASSERT(write_to_file(path, "initial", 7));

    FileHandle handle = INVALID_FILE_HANDLE;
    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!create_file(path, handle, true));
    }

    TEST_ASSERT(file_contains_for_test(path, StrView("initial")));
    return true;
}

TEST(test_ezbuild_open_file_missing_and_existing) {
    TestFileGuard existing_guard("ezbuild_open_existing.txt");
    auto existing = StrView("ezbuild_open_existing.txt");
    TEST_ASSERT(write_to_file(existing, "data", 4));

    FileHandle handle = INVALID_FILE_HANDLE;
    TEST_ASSERT(open_file(existing, handle));
    TEST_ASSERT(close_file(handle));

    TestFileGuard missing_guard("ezbuild_open_missing.txt");
    auto missing = StrView("ezbuild_open_missing.txt");
    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!open_file(missing, handle));
    }

    return true;
}

TEST(test_ezbuild_open_file_write_flags) {
    TestFileGuard guard("ezbuild_open_write.txt");
    auto path = StrView("ezbuild_open_write.txt");

    TEST_ASSERT(write_to_file(path, "init", 4));

    FileHandle handle = INVALID_FILE_HANDLE;
    TEST_ASSERT(open_file(path, handle, FlagsFile::FILE_OPEN_WRITE));
    TEST_ASSERT(write_to_file(handle, "replace", 7));
    TEST_ASSERT(close_file(handle));

    TEST_ASSERT(file_contains_for_test(path, StrView("replace")));
    return true;
}

TEST(test_ezbuild_close_and_write_invalid_handles) {
    ScopedLogger mute(logger_muted);
    TEST_ASSERT(!close_file(INVALID_FILE_HANDLE));
    TEST_ASSERT(!write_to_file(INVALID_FILE_HANDLE, "x", 1));
    return true;
}

TEST(test_ezbuild_write_to_file_handle_content) {
    TestFileGuard guard("ezbuild_write_handle.txt");
    auto path = StrView("ezbuild_write_handle.txt");

    FileHandle handle = INVALID_FILE_HANDLE;
    TEST_ASSERT(create_file(path, handle));
    TEST_ASSERT(write_to_file(handle, "hello", 5));
    TEST_ASSERT(close_file(handle));

    TEST_ASSERT(file_contains_for_test(path, StrView("hello")));
    return true;
}

TEST(test_ezbuild_rename_file_missing_and_empty) {
    TestFolderRootGuard guard("ezbuild_rename_missing");

    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!rename_file(StrView(""), StrView("ezbuild_rename_missing/to.txt")));
        TEST_ASSERT(!rename_file(StrView("ezbuild_rename_missing/from.txt"), StrView("")));
        TEST_ASSERT(!rename_file(StrView("ezbuild_rename_missing/from.txt"), StrView("ezbuild_rename_missing/to.txt")));
    }

    return true;
}

TEST(test_ezbuild_rename_file_moves_content) {
    TestFolderRootGuard guard("ezbuild_rename");
    auto from = StrView("ezbuild_rename/from.txt");
    auto to = StrView("ezbuild_rename/to.txt");

    TEST_ASSERT(create_folder(StrView("ezbuild_rename")));
    TEST_ASSERT(write_to_file(from, "moved", 5));
    TEST_ASSERT(rename_file(from, to));

    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!is_file_exists(from));
    }

    TEST_ASSERT(is_file_exists(to));
    TEST_ASSERT(file_contains_for_test(to, StrView("moved")));
    return true;
}

TEST(test_ezbuild_rename_file_replaces_existing) {
    TestFolderRootGuard guard("ezbuild_rename_replace");
    auto from = StrView("ezbuild_rename_replace/from.txt");
    auto to = StrView("ezbuild_rename_replace/to.txt");

    TEST_ASSERT(create_folder(StrView("ezbuild_rename_replace")));
    TEST_ASSERT(write_to_file(from, "moved", 5));
    TEST_ASSERT(write_to_file(to, "old", 3));
    TEST_ASSERT(rename_file(from, to));

    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!is_file_exists(from));
    }

    TEST_ASSERT(file_contains_for_test(to, StrView("moved")));
    return true;
}

TEST(test_ezbuild_delete_file_directory_fails) {
    TestFolderRootGuard guard("ezbuild_delete_file_directory");
    auto path = StrView("ezbuild_delete_file_directory");

    TEST_ASSERT(create_folder(path));

    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!delete_file(path));
    }

    return true;
}

TEST(test_ezbuild_delete_folder_empty_existing_and_nonempty) {
    TestFolderRootGuard guard("test_delete_folder_empty");
    auto root = StrView("test_delete_folder_empty");

    TEST_ASSERT(create_folder(root));
    TEST_ASSERT(delete_folder(root));
    TEST_ASSERT(!folder_exists_for_test(root));

    TEST_ASSERT(create_folder(root));
    TEST_ASSERT(write_to_file(StrView("test_delete_folder_empty/file.txt"), nullptr, 0));

    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!delete_folder(root));
    }

    return true;
}

TEST(test_ezbuild_read_entire_file_path_and_missing) {
    TestFileGuard guard("ezbuild_read_entire.txt");
    auto exists = StrView("ezbuild_read_entire.txt");
    TEST_ASSERT(write_to_file(exists, "hello", 5));

    StrBuilder buffer(get_global_allocator());
    TEST_ASSERT(read_entire_file(exists, buffer));
    TEST_ASSERT(buffer.count() == 5);
    TEST_ASSERT(buffer.to_string_view().equals(StrView("hello")));
    buffer.cleanup();

    TestFileGuard missing_guard("ezbuild_read_missing.txt");
    auto missing = StrView("ezbuild_read_missing.txt");
    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!read_entire_file(missing, buffer));
    }
    buffer.cleanup();

    return true;
}

TEST(test_ezbuild_read_entire_file_handle_content) {
    TestFileGuard guard("ezbuild_read_handle.txt");
    auto path = StrView("ezbuild_read_handle.txt");
    TEST_ASSERT(write_to_file(path, "world", 5));

    FileHandle handle = INVALID_FILE_HANDLE;
    TEST_ASSERT(open_file(path, handle));

    StrBuilder buffer(get_global_allocator());
    TEST_ASSERT(read_entire_file(handle, buffer));
    TEST_ASSERT(buffer.count() == 5);
    TEST_ASSERT(buffer.to_string_view().equals(StrView("world")));
    buffer.cleanup();

    TEST_ASSERT(close_file(handle));
    return true;
}

TEST(test_ezbuild_get_file_size_and_time) {
    TestFileGuard guard("ezbuild_size_time.txt");
    auto path = StrView("ezbuild_size_time.txt");
    TEST_ASSERT(write_to_file(path, "hello", 5));

    FileHandle handle = INVALID_FILE_HANDLE;
    TEST_ASSERT(open_file(path, handle));

    usize file_size = 0;
    TEST_ASSERT(get_file_size(handle, file_size));
    TEST_ASSERT(file_size == 5);

    FileTime file_time = {};
    TEST_ASSERT(get_file_time(handle, file_time));

    TEST_ASSERT(close_file(handle));
    return true;
}

TEST(test_ezbuild_compare_file_time_values) {
#if defined(_WIN32)
    FileTimeUnit older = {1, 0};
    FileTimeUnit newer = {2, 0};
#else
    FileTimeUnit older = 1;
    FileTimeUnit newer = 2;
#endif

    TEST_ASSERT(compare_file_time(older, newer) < 0);
    TEST_ASSERT(compare_file_time(newer, older) > 0);
    TEST_ASSERT(compare_file_time(newer, newer) == 0);
    return true;
}

TEST(test_ezbuild_last_error_code_and_message) {
    TestFileGuard guard("ezbuild_last_error.txt");
    auto missing = StrView("ezbuild_last_error.txt");

    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!is_file_exists(missing));
    }

    const usize code = get_last_error_code();
    TEST_ASSERT(code != 0);

    const char* msg = nullptr;
    {
        ScopedLogger mute(logger_muted);
        msg = get_error_message();
    }

    TEST_ASSERT(msg != nullptr);
    TEST_ASSERT(msg[0] != '\0');
    return true;
}

TEST(test_ezbuild_read_folder_lists_entries_and_types) {
    TestFolderRootGuard guard("test_read_folder_types");
    auto root = StrView("test_read_folder_types");

    TEST_ASSERT(create_folder(root));
    TEST_ASSERT(create_folder(StrView("test_read_folder_types/sub")));
    TEST_ASSERT(write_to_file(StrView("test_read_folder_types/file.txt"), nullptr, 0));

    Array<FileEntry> files(get_global_allocator());
    TEST_ASSERT(read_folder(root, files));
    TEST_ASSERT(files.count() == 2);

    bool saw_directory = false;
    bool saw_file = false;
    for (usize i = 0; i < files.count(); ++i) {
        FileEntry& entry = files[i];
        if (entry.name.equals(StrView("sub"))) {
            saw_directory = (entry.type == FileType::DIRECTORY);
        }
        if (entry.name.equals(StrView("file.txt"))) {
            saw_file = (entry.type == FileType::NORMAL);
        }
    }

    TEST_ASSERT(saw_directory);
    TEST_ASSERT(saw_file);

    files.cleanup();
    return true;
}

TEST(test_ezbuild_file_entry_type_names) {
    FileEntry normal(StrView("file.txt"));
    FileEntry directory(StrView("folder"), FileType::DIRECTORY);
    FileEntry symlink(StrView("link"), FileType::SYMLINK);
    FileEntry other(StrView("other"), FileType::OTHER);

    TEST_ASSERT(StrView(normal.get_type_name()).equals(StrView("File")));
    TEST_ASSERT(StrView(directory.get_type_name()).equals(StrView("Directory")));
    TEST_ASSERT(StrView(symlink.get_type_name()).equals(StrView("Symlink")));
    TEST_ASSERT(StrView(other.get_type_name()).equals(StrView("Other")));
    return true;
}

TEST(test_ezbuild_is_argument_set_and_was_script_rebuilt) {
    char* argv[] = { const_cast<char*>("--force"), const_cast<char*>("value") };
    TEST_ASSERT(is_argument_set(StrView("--force"), 2, argv));
    TEST_ASSERT(!is_argument_set(StrView("--missing"), 2, argv));

    char* rebuilt_argv[] = { const_cast<char*>("EZBUILD_REBUILT") };
    TEST_ASSERT(was_script_rebuilt(1, rebuilt_argv));

    char* normal_argv[] = { const_cast<char*>("normal") };
    TEST_ASSERT(!was_script_rebuilt(1, normal_argv));

    TEST_ASSERT(!was_script_rebuilt(0, nullptr));
    return true;
}

TEST(test_ezbuild_system_and_compiler_names) {
    const auto system = get_system();
    TEST_ASSERT(system != FlagsSystem::UNKNOWN);

#if defined(_WIN32)
    TEST_ASSERT(system == FlagsSystem::WINDOWS);
    TEST_ASSERT(StrView(get_system_name(system)).equals(StrView("Windows")));
#endif

    TEST_ASSERT(get_system_info().number_of_processors > 0);

    const auto compiler = get_compiler();
    TEST_ASSERT(compiler != FlagsCompiler::UNKNOWN);

    TEST_ASSERT(StrView(get_compiler_name(FlagsCompiler::CLANG, true)).equals(StrView("clang++")));
    TEST_ASSERT(StrView(get_compiler_name(FlagsCompiler::CLANG, false)).equals(StrView("clang")));
    TEST_ASSERT(StrView(get_compiler_name(FlagsCompiler::GCC, true)).equals(StrView("g++")));
    TEST_ASSERT(StrView(get_compiler_name(FlagsCompiler::GCC, false)).equals(StrView("gcc")));
    TEST_ASSERT(StrView(get_compiler_name(FlagsCompiler::MSVC, true)).equals(StrView("cl")));
    return true;
}

TEST(test_ezbuild_get_compiler_from_name) {
    TEST_ASSERT(get_compiler_from_name(StrView("clang++")) == FlagsCompiler::CLANG);
    TEST_ASSERT(get_compiler_from_name(StrView("clang")) == FlagsCompiler::CLANG);
    TEST_ASSERT(get_compiler_from_name(StrView("g++")) == FlagsCompiler::GCC);
    TEST_ASSERT(get_compiler_from_name(StrView("gcc")) == FlagsCompiler::GCC);
    TEST_ASSERT(get_compiler_from_name(StrView("cl.exe")) == FlagsCompiler::MSVC);
    TEST_ASSERT(get_compiler_from_name(StrView("foo")) == FlagsCompiler::UNKNOWN);
    return true;
}

TEST(test_ezbuild_is_command_in_path) {
    ScopedLogger mute(logger_muted);

    TEST_ASSERT(!is_command_in_path(StrView("")));
    TEST_ASSERT(!is_command_in_path(StrView("ezbuild_missing_command_123")));
    TEST_ASSERT(!is_command_in_path(StrView("ezbuild_missing_folder/ezbuild_missing_command_123")));

    // Commands which exist on every supported OS
#if defined(_WIN32)
    TEST_ASSERT(is_command_in_path(StrView("cmd")));
    TEST_ASSERT(is_command_in_path(StrView("cmd.exe")));
#else
    TEST_ASSERT(is_command_in_path(StrView("sh")));
    TEST_ASSERT(is_command_in_path(StrView("/bin/sh")));
#endif

    return true;
}

TEST(test_ezbuild_cmd_check_compiler_available) {
    {
        Cmd missing_path_cmd = {};
        missing_path_cmd.start_build(ExecutableOptions{}, StrView("ezbuild_missing_folder/ezbuild_missing_compiler.exe"));
        {
            ScopedLogger mute(logger_muted);
            TEST_ASSERT(!missing_path_cmd.check_compiler_available());
        }
        missing_path_cmd.clear();
    }

    {
        Cmd missing_cmd = {};
        missing_cmd.start_build(ExecutableOptions{}, StrView("ezbuild_missing_compiler.exe"));
        {
            ScopedLogger mute(logger_muted);
            TEST_ASSERT(!missing_cmd.check_compiler_available());
        }
    }

    {
        // Existing system command is used as "compiler", so this test does not depend on a compiler being installed
#if defined(_WIN32)
        StrView existing_command = StrView("cmd.exe");
#else
        StrView existing_command = StrView("sh");
#endif
        Cmd existing_cmd = {};
        existing_cmd.start_build(ExecutableOptions{}, existing_command);
        TEST_ASSERT(existing_cmd.check_compiler_available());
    }

    return true;
}

TEST(test_ezbuild_cmd_effective_compiler_name) {
    Cmd custom_cmd = {};
    custom_cmd.start_build(ExecutableOptions{}, StrView("custom_compiler.exe"));
    TEST_ASSERT(custom_cmd.get_effective_compiler_name().equals(StrView("custom_compiler.exe")));

    Cmd default_cmd = {};
    default_cmd.start_build(ExecutableOptions{});
    TEST_ASSERT(default_cmd.get_effective_compiler_name().equals(StrView(get_compiler_name(get_compiler(), true))));

    Cmd c_cmd = {};
    c_cmd.start_build(ExecutableOptions {.is_cpp = false});
    TEST_ASSERT(c_cmd.get_effective_compiler_name().equals(StrView(get_compiler_name(get_compiler(), false))));
    return true;
}

TEST(test_ezbuild_cmd_end_build_missing_compiler_fails) {
    TestFolderRootGuard guard("test_end_build_missing_compiler");
    TEST_ASSERT(create_folder(StrView("test_end_build_missing_compiler")));
    TEST_ASSERT(write_to_file(StrView("test_end_build_missing_compiler/src.cpp"), "int main(){return 0;}", sizeof("int main(){return 0;}") - 1));

    Cmd cmd = {};
    cmd.start_build(ExecutableOptions{}, StrView("ezbuild_missing_compiler.exe"));
    cmd.output_folder(StrView("test_end_build_missing_compiler/build"));
    cmd.add_source_file(StrView("test_end_build_missing_compiler/src.cpp"));

    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!cmd.end_build(false, true));
    }

    // Dependency file must not be created when the compiler is not available
    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!is_file_exists(StrView("test_end_build_missing_compiler/build/src.d")));
        TEST_ASSERT(!is_file_exists(StrView("test_end_build_missing_compiler/build/src_cl.d")));
    }
    return true;
}

TEST(test_ezbuild_cmd_clear_and_reset) {
    Cmd cmd = {};
    cmd.start_build(ExecutableOptions{}, "clang++");
    cmd.output_file(StrView("out"), true);
    cmd.add_source_file(StrView("a.cpp"));
    cmd.add_cpp_flag(StrView("-custom"));
    cmd.add_define(StrView("DEF"));
    cmd.add_linker_flag(StrView("-flag"));
    cmd.add_run_argument(StrView("arg"));
    cmd.add_library_path(StrView("libdir"));

    TEST_ASSERT(cmd._build_started);
    TEST_ASSERT(cmd.output_name.equals(StrView("out")));
    TEST_ASSERT(cmd.output_contains_ext);
    TEST_ASSERT(cmd.source_files.count() == 1);
    TEST_ASSERT(cmd.source_files_output.count() == 1);
    TEST_ASSERT(cmd.custom_flags.count() == 1);
    TEST_ASSERT(cmd.defines.count() == 1);
    TEST_ASSERT(cmd.linker_flags.count() == 1);
    TEST_ASSERT(cmd.custom_arguments.count() == 1);
    TEST_ASSERT(cmd.link_libraries_paths.count() == 1);

    cmd.clear();

    TEST_ASSERT(!cmd._build_started);
    TEST_ASSERT(cmd.to_string_view().size == 0);
    TEST_ASSERT(cmd.source_files.count() == 0);
    TEST_ASSERT(cmd.source_files_output.count() == 0);
    TEST_ASSERT(cmd.custom_flags.count() == 0);
    TEST_ASSERT(cmd.defines.count() == 0);
    TEST_ASSERT(cmd.linker_flags.count() == 0);
    TEST_ASSERT(cmd.custom_arguments.count() == 0);
    TEST_ASSERT(cmd.link_libraries_paths.count() == 0);
    TEST_ASSERT(cmd.output_name.equals(StrView("a")));
    TEST_ASSERT(cmd._output_folder.equals(StrView(".build")));
    TEST_ASSERT(!cmd.output_contains_ext);
    TEST_ASSERT(cmd.incremental_build);
    TEST_ASSERT(cmd.max_concurrent_processes == 0);
    TEST_ASSERT(cmd._custom_compiler.equals(StrView("")));

    cmd.start_build(ExecutableOptions{}, "clang++");
    cmd.add_source_file(StrView("b.cpp"));
    cmd.reset();

    TEST_ASSERT(cmd.to_string_view().size == 0);
    TEST_ASSERT(cmd._build_started);
    TEST_ASSERT(cmd.source_files.count() == 1);
    return true;
}

TEST(test_ezbuild_cmd_trim_command) {
    Cmd cmd = {};
    cmd.append(StrView("  hello  "));

    auto view = finalize_cmd_command(cmd);
    TEST_ASSERT(view.equals(StrView("hello")));
    return true;
}

TEST(test_ezbuild_cmd_output_file_and_append_output_name) {
    Cmd cmd = {};
    cmd.start_build(ExecutableOptions{}, "clang++");
    cmd.output_file(StrView("app"));
    cmd.append_output_name(FlagsCompiler::CLANG);

    auto view = finalize_cmd_command(cmd);
    TEST_ASSERT(view.contains(StrView("-o ./app")));

    Cmd noflag_cmd = {};
    noflag_cmd.start_build(ExecutableOptions{}, "clang++");
    noflag_cmd.output_file(StrView("app"));
    noflag_cmd.append_output_name(FlagsCompiler::CLANG, false);

    auto noflag_view = finalize_cmd_command(noflag_cmd);
    TEST_ASSERT(noflag_view.contains(StrView("./app")));
    TEST_ASSERT(!noflag_view.contains(StrView("-o ./app")));

    Cmd slash_cmd = {};
    slash_cmd.start_build(ExecutableOptions{}, "clang++");
    slash_cmd.output_file(StrView("dir/app"));
    slash_cmd.append_output_name(FlagsCompiler::CLANG);

    auto slash_view = finalize_cmd_command(slash_cmd);
    TEST_ASSERT(slash_view.contains(StrView("-o dir/app")));
    return true;
}

TEST(test_ezbuild_cmd_push_flag_output) {
    Cmd cmd = {};
    cmd.start_build(ExecutableOptions{}, "cl.exe");
    cmd.reset();
    cmd.push_flag_output(FlagsCompiler::MSVC, false);

    auto msvc_view = finalize_cmd_command(cmd);
    TEST_ASSERT(msvc_view.contains(StrView("/Fe:")));

    Cmd clang_cmd = {};
    clang_cmd.start_build(ExecutableOptions{}, "clang++");
    clang_cmd.reset();
    clang_cmd.push_flag_output(FlagsCompiler::CLANG, false);

    auto clang_view = finalize_cmd_command(clang_cmd);
    TEST_ASSERT(clang_view.contains(StrView("-o")));
    return true;
}

TEST(test_ezbuild_cmd_push_debug_optimization_warning_std_flags) {
    Cmd msvc_cmd = {};
    msvc_cmd.start_build(ExecutableOptions{}, "cl.exe");

    auto before_none = msvc_cmd.to_string_view().size;
    msvc_cmd.push_flag_optimization(FlagsOptimization::NONE, FlagsCompiler::MSVC);
    auto after_none = msvc_cmd.to_string_view().size;
    TEST_ASSERT(after_none == before_none);

    msvc_cmd.push_flag_debug(FlagsCompiler::MSVC);
    msvc_cmd.push_flag_warning(FlagsWarning::ALL, FlagsCompiler::MSVC);
    msvc_cmd.push_flag_optimization(FlagsOptimization::BASIC, FlagsCompiler::MSVC);
    msvc_cmd.push_flag_std(FlagsSTD::CPPLatest, true, FlagsCompiler::MSVC);

    auto msvc_view = finalize_cmd_command(msvc_cmd);
    TEST_ASSERT(msvc_view.contains(StrView("/Zi")));
    TEST_ASSERT(msvc_view.contains(StrView("/W4")));
    TEST_ASSERT(msvc_view.contains(StrView("/O1")));
    TEST_ASSERT(msvc_view.contains(StrView("/std:c++latest")));

    Cmd clang_cmd = {};
    clang_cmd.start_build(ExecutableOptions{}, "clang++");
    clang_cmd.push_flag_debug(FlagsCompiler::CLANG);
    clang_cmd.push_flag_warning(FlagsWarning::ALL_FATAL, FlagsCompiler::CLANG);
    clang_cmd.push_flag_optimization(FlagsOptimization::SPEED, FlagsCompiler::CLANG);
    clang_cmd.push_flag_std(FlagsSTD::CPPLatest, true, FlagsCompiler::CLANG);

    auto clang_view = finalize_cmd_command(clang_cmd);
    TEST_ASSERT(clang_view.contains(StrView("-g")));
    TEST_ASSERT(clang_view.contains(StrView("-Wall")));
    TEST_ASSERT(clang_view.contains(StrView("-Wfatal-errors")));
    TEST_ASSERT(clang_view.contains(StrView("-Ofast")));
    TEST_ASSERT(clang_view.contains(StrView("-std=c++20")));
    return true;
}

TEST(test_ezbuild_cmd_append_custom_linker_libraries_and_paths) {
    Cmd clang_cmd = {};
    clang_cmd.start_build(ExecutableOptions{}, "clang++");
    clang_cmd.add_cpp_flag(StrView("--custom"));
    clang_cmd.append_custom_flags();
    clang_cmd.add_linker_flag(StrView("-foo"));
    clang_cmd.add_linker_flag(StrView("-bar"));
    clang_cmd.append_linker_flags(FlagsCompiler::CLANG);
    clang_cmd.add_library_path(StrView("libpath"));
    clang_cmd.append_libraries_paths();
    clang_cmd.link_library(StrView("foo"));
    clang_cmd.append_libraries();

    auto clang_view = finalize_cmd_command(clang_cmd);
    TEST_ASSERT(clang_view.contains(StrView("--custom")));
    TEST_ASSERT(clang_view.contains(StrView("-Wl,-foo,-bar")));
    TEST_ASSERT(clang_view.contains(StrView("-Llibpath")));
    TEST_ASSERT(clang_view.contains(StrView("-lfoo")));

    Cmd msvc_cmd = {};
    msvc_cmd.start_build(ExecutableOptions{}, "cl.exe");
    msvc_cmd.add_library_path(StrView("testpath"));
    msvc_cmd.append_libraries_paths();
    msvc_cmd.link_library(StrView("test.lib"));
    msvc_cmd.append_libraries();

    auto msvc_view = finalize_cmd_command(msvc_cmd);
    TEST_ASSERT(msvc_view.contains(StrView("/link ")));
    TEST_ASSERT(msvc_view.contains(StrView("/LIBPATH:testpath")));
    TEST_ASSERT(msvc_view.contains(StrView("test.lib")));
    TEST_ASSERT(!msvc_view.contains(StrView("-ltest.lib")));
    return true;
}

TEST(test_ezbuild_cmd_storage_counts) {
    Cmd cmd = {};
    cmd.start_build(ExecutableOptions{}, "clang++");

    const StrView paths[] = { StrView("inc1"), StrView("inc2") };
    const StrView libs[] = { StrView("foo"), StrView("bar") };
    const StrView defines[] = { StrView("A"), StrView("B") };

    cmd.add_include_paths(paths, 2);
    cmd.link_libraries_batch(libs, 2);
    cmd.add_defines(defines, 2);
    cmd.add_run_argument(StrView("run_arg"));

    TEST_ASSERT(cmd.source_paths.count() == 2);
    TEST_ASSERT(cmd.link_libraries.count() == 2);
    TEST_ASSERT(cmd.defines.count() == 2);
    TEST_ASSERT(cmd.custom_arguments.count() == 1);
    TEST_ASSERT(cmd.to_string_view().contains(StrView("-Iinc1")));
    return true;
}

TEST(test_ezbuild_cmd_add_source_files_and_output_paths) {
    Cmd cmd = {};
    const StrView files[] = { StrView("src/a.cpp"), StrView("src/b.cpp") };
    cmd.add_source_files(files, 2);

    TEST_ASSERT(cmd.source_files.count() == 2);
    TEST_ASSERT(cmd.source_files_output.count() == 2);

    StrView out0 = cmd.source_files_output[0];
    StrView out1 = cmd.source_files_output[1];

    TEST_ASSERT(out0.contains(StrView("src/a.obj")));
    TEST_ASSERT(out1.contains(StrView("src/b.obj")));
    TEST_ASSERT(!out1.contains(StrView("src/b.cpp")));
    return true;
}

TEST(test_ezbuild_cmd_include_sources_from_folder) {
    TestFolderRootGuard guard("test_cmd_include_sources");

    TEST_ASSERT(create_folder(StrView("test_cmd_include_sources")));
    TEST_ASSERT(create_folder(StrView("test_cmd_include_sources/sub")));
    TEST_ASSERT(write_to_file(StrView("test_cmd_include_sources/a.cpp"), "int main() {}", 12));
    TEST_ASSERT(write_to_file(StrView("test_cmd_include_sources/sub/b.cpp"), "int x;", 6));

    Cmd cmd = {};
    TEST_ASSERT(cmd.include_sources_from_folder(StrView("test_cmd_include_sources"), false));
    TEST_ASSERT(cmd.source_files.count() == 1);

    cmd.clear();
    TEST_ASSERT(cmd.include_sources_from_folder(StrView("test_cmd_include_sources"), true));
    TEST_ASSERT(cmd.source_files.count() == 2);
    return true;
}

TEST(test_ezbuild_read_dependencies_non_msvc) {
    TestFolderRootGuard guard("test_read_deps");

    TEST_ASSERT(create_folder(StrView("test_read_deps")));
    TEST_ASSERT(write_to_file(StrView("test_read_deps/src.cpp"), "int main() {}", 12));
    TEST_ASSERT(write_to_file(StrView("test_read_deps/header.h"), "int x;", 6));

    char content[] = "src.d: src.cpp header.h\n";
    TEST_ASSERT(write_to_file(StrView("test_read_deps/src.d"), content, sizeof(content) - 1));

    Array<StrView> deps(get_global_allocator());
    TEST_ASSERT(read_dependencies(StrView("src.cpp"), deps, StrView("test_read_deps"), StrView("clang++")));
    TEST_ASSERT(deps.count() == 1);
    TEST_ASSERT(deps[0].contains(StrView("header.h")));

    deps.cleanup();
    return true;
}

TEST(test_ezbuild_read_dependencies_missing_and_invalid) {
    Array<StrView> deps(get_global_allocator());
    ScopedLogger mute(logger_muted);

    TEST_ASSERT(!read_dependencies(StrView("src.txt"), deps, StrView("test_read_deps_missing"), StrView("clang++")));
    deps.cleanup();

    TEST_ASSERT(!read_dependencies(StrView("src.cpp"), deps, StrView("test_read_deps_missing"), StrView("clang++")));
    deps.cleanup();

    return true;
}

TEST(test_ezbuild_file_needs_rebuilt_missing_errors) {
    TestFolderRootGuard guard("test_file_needs_rebuilt_missing");

    {
        ScopedLogger mute(logger_muted);
        LocalArray<StrView> deps(get_global_allocator());
        TEST_ASSERT(file_needs_rebuilt(StrView("test_file_needs_rebuilt_missing/target.txt"), deps) == Result::SL_ERROR);

        TEST_ASSERT(create_folder(StrView("test_file_needs_rebuilt_missing")));
        TEST_ASSERT(write_to_file(StrView("test_file_needs_rebuilt_missing/target.txt"), "x", 1));

        deps.push(StrView("test_file_needs_rebuilt_missing/missing_dep.txt"));
        TEST_ASSERT(file_needs_rebuilt(StrView("test_file_needs_rebuilt_missing/target.txt"), deps) == Result::SL_ERROR);
    }

    return true;
}

#ifdef _WIN32
TEST(test_ezbuild_file_needs_rebuilt_older_target_needs_rebuild) {
    TestFolderRootGuard guard("test_file_needs_rebuilt");
    auto target = StrView("test_file_needs_rebuilt/target.txt");
    auto dep = StrView("test_file_needs_rebuilt/dep.txt");

    TEST_ASSERT(create_folder(StrView("test_file_needs_rebuilt")));
    TEST_ASSERT(write_to_file(target, "x", 1));
    TEST_ASSERT(write_to_file(dep, "x", 1));

    FileTimeUnit older = {100, 0};
    FileTimeUnit newer = {200000000, 0};

    TEST_ASSERT(set_file_write_time(target, older));
    TEST_ASSERT(set_file_write_time(dep, newer));

    LocalArray<StrView> deps(get_global_allocator());
    deps.push(dep);
    TEST_ASSERT(file_needs_rebuilt(target, deps) == Result::SL_TRUE);
    return true;
}
#endif

#ifdef _WIN32
TEST(test_ezbuild_file_needs_rebuilt_newer_target_does_not_rebuild) {
    TestFolderRootGuard guard("test_file_needs_rebuilt_newer");
    auto target = StrView("test_file_needs_rebuilt_newer/target.txt");
    auto dep = StrView("test_file_needs_rebuilt_newer/dep.txt");

    TEST_ASSERT(create_folder(StrView("test_file_needs_rebuilt_newer")));
    TEST_ASSERT(write_to_file(target, "x", 1));
    TEST_ASSERT(write_to_file(dep, "x", 1));

    FileTimeUnit older = {100, 0};
    FileTimeUnit newer = {200000000, 0};

    TEST_ASSERT(set_file_write_time(target, newer));
    TEST_ASSERT(set_file_write_time(dep, older));

    LocalArray<StrView> deps(get_global_allocator());
    deps.push(dep);
    TEST_ASSERT(file_needs_rebuilt(target, deps) == Result::SL_FALSE);
    return true;
}
#endif

TEST(test_ezbuild_file_needs_rebuilt_cpp_missing_obj_error) {
    TestFolderRootGuard guard("test_cpp_rebuild_missing");
    ScopedLogger mute(logger_muted);

    TEST_ASSERT(file_needs_rebuilt_cpp(
        StrView("test_cpp_rebuild_missing/obj.obj"),
        StrView("test_cpp_rebuild_missing/src.cpp"),
        StrView(""),
        StrView("clang++")
    ) == Result::SL_ERROR);

    return true;
}

#ifdef _WIN32
TEST(test_ezbuild_file_needs_rebuilt_cpp_older_obj_needs_rebuild) {
    TestFolderRootGuard guard("test_cpp_rebuild");
    auto obj = StrView("test_cpp_rebuild/obj.obj");
    auto src = StrView("test_cpp_rebuild/src.cpp");
    auto header = StrView("test_cpp_rebuild/header.h");
    auto dep = StrView("test_cpp_rebuild/src.d");

    TEST_ASSERT(create_folder(StrView("test_cpp_rebuild")));
    TEST_ASSERT(write_to_file(obj, "x", 1));
    TEST_ASSERT(write_to_file(src, "x", 1));
    TEST_ASSERT(write_to_file(header, "x", 1));

    char content[] = "test_cpp_rebuild/src.d: test_cpp_rebuild/src.cpp test_cpp_rebuild/header.h\n";
    TEST_ASSERT(write_to_file(dep, content, sizeof(content) - 1));

    FileTimeUnit obj_older = {100, 0};
    FileTimeUnit src_newer = {200000000, 0};

    TEST_ASSERT(set_file_write_time(obj, obj_older));
    TEST_ASSERT(set_file_write_time(src, src_newer));
    TEST_ASSERT(set_file_write_time(header, src_newer));

    TEST_ASSERT(file_needs_rebuilt_cpp(obj, src, StrView(""), StrView("clang++")) == Result::SL_TRUE);
    return true;
}
#endif

#ifdef _WIN32
TEST(test_ezbuild_file_needs_rebuilt_cpp_newer_obj_does_not_rebuild) {
    TestFolderRootGuard guard("test_cpp_rebuild_newer");
    auto obj = StrView("test_cpp_rebuild_newer/obj.obj");
    auto src = StrView("test_cpp_rebuild_newer/src.cpp");
    auto header = StrView("test_cpp_rebuild_newer/header.h");
    auto dep = StrView("test_cpp_rebuild_newer/src.d");

    TEST_ASSERT(create_folder(StrView("test_cpp_rebuild_newer")));
    TEST_ASSERT(write_to_file(obj, "x", 1));
    TEST_ASSERT(write_to_file(src, "x", 1));
    TEST_ASSERT(write_to_file(header, "x", 1));

    char content[] = "test_cpp_rebuild_newer/src.d: test_cpp_rebuild_newer/src.cpp test_cpp_rebuild_newer/header.h\n";
    TEST_ASSERT(write_to_file(dep, content, sizeof(content) - 1));

    FileTimeUnit obj_newer = {200000000, 0};
    FileTimeUnit older = {100, 0};

    TEST_ASSERT(set_file_write_time(obj, obj_newer));
    TEST_ASSERT(set_file_write_time(src, older));
    TEST_ASSERT(set_file_write_time(header, older));

    TEST_ASSERT(file_needs_rebuilt_cpp(obj, src, StrView(""), StrView("clang++")) == Result::SL_FALSE);
    return true;
}
#endif

TEST(test_ezbuild_cmd_end_build_run_exit_code) {
    // end_build(run = true) must fail if the launched program failed, otherwise a broken program
    // makes the build script exit with 0
    {
        ScopedLogger mute(logger_muted);
        if (!is_command_in_path(StrView(get_compiler_name(get_compiler(), true))))
            return true; // No compiler in this environment, nothing to check here
    }

    TestFolderRootGuard guard("test_end_build_run_exit_code");
    TEST_ASSERT(create_folder(StrView("test_end_build_run_exit_code")));
    TEST_ASSERT(write_to_file(StrView("test_end_build_run_exit_code/failing.cpp"), "int main(){return 3;}", sizeof("int main(){return 3;}") - 1));
    TEST_ASSERT(write_to_file(StrView("test_end_build_run_exit_code/passing.cpp"), "int main(){return 0;}", sizeof("int main(){return 0;}") - 1));

    {
        Cmd cmd = {};
        cmd.start_build(ExecutableOptions{ .incremental_build = false, .debug = false });
        cmd.output_folder(StrView("test_end_build_run_exit_code/build"));
        cmd.output_file(StrView("test_end_build_run_exit_code/failing_program"));
        cmd.add_source_file(StrView("test_end_build_run_exit_code/failing.cpp"));
        {
            ScopedLogger mute(logger_muted);
            TEST_ASSERT(!cmd.end_build(true, true));
        }
        cmd.clear();
    }

    {
        Cmd cmd = {};
        cmd.start_build(ExecutableOptions{ .incremental_build = false, .debug = false });
        cmd.output_folder(StrView("test_end_build_run_exit_code/build"));
        cmd.output_file(StrView("test_end_build_run_exit_code/passing_program"));
        cmd.add_source_file(StrView("test_end_build_run_exit_code/passing.cpp"));
        {
            ScopedLogger mute(logger_muted);
            TEST_ASSERT(cmd.end_build(true, true));
        }
        cmd.clear();
    }
    return true;
}

namespace {
    char _captured_build_log[4096] = {};
    usize _captured_build_log_length = 0;

    void logger_capture_build_log(LogLevel level, const char* const format, va_list args)
    {
        UNUSED(level);
        const usize capacity = sizeof(_captured_build_log) - _captured_build_log_length;
        const int written = vsnprintf(_captured_build_log + _captured_build_log_length, capacity, format, args);
        if (written > 0) _captured_build_log_length += (usize)written;
    }

    StrView first_line(StrView text)
    {
        usize end = text.find_first_of_chars("\r\n");
        if (end == StrView::INVALID_INDEX) end = text.size;
        return StrView(text.data, end);
    }

    StrView read_build_info_compiler(StrView info_path, StrBuilder& content_out)
    {
        ScopedLogger mute(logger_muted);
        if (!read_entire_file(info_path, content_out)) return StrView();
        return first_line(content_out.to_string_view());
    }
}

TEST(test_ezbuild_cmd_build_info_tracks_compiler) {
    {
        ScopedLogger mute(logger_muted);
        if (!is_command_in_path(StrView(get_compiler_name(get_compiler(), true))))
            return true; // No compiler in this environment, nothing to check here
    }

    TestFolderRootGuard guard("test_build_info");
    TEST_ASSERT(create_folder(StrView("test_build_info")));
    TEST_ASSERT(write_to_file(StrView("test_build_info/main.cpp"), "int main(){return 0;}", sizeof("int main(){return 0;}") - 1));
    TEST_ASSERT(write_to_file(StrView("test_build_info/helper.cpp"), "int helper(){return 1;}", sizeof("int helper(){return 1;}") - 1));

    const StrView info_path = StrView("test_build_info/objs/ezbuild_info.txt");
    const StrView main_obj = StrView("test_build_info/objs/test_build_info/main.cpp.obj");
    const StrView helper_obj = StrView("test_build_info/objs/test_build_info/helper.cpp.obj");
    const StrView stale_obj = StrView("test_build_info/objs/stale.obj");
    const StrView stale_file = StrView("test_build_info/objs/stale.txt");
    StrView compiler_name = {};
    StrView captured_log = {};

    auto build = [&](bool capture) -> bool {
        Cmd cmd = {};
        cmd.start_build(ExecutableOptions{ .debug = false });
        cmd.output_folder(StrView("test_build_info/objs"));
        cmd.output_file(StrView("test_build_info/program"));
        cmd.add_source_file(StrView("test_build_info/main.cpp"));
        cmd.add_source_file(StrView("test_build_info/helper.cpp"));

        bool result = false;
        if (capture) {
            ScopedLogger capture_logger(logger_capture_build_log);
            _captured_build_log_length = 0;
            result = cmd.end_build(false);
            captured_log = StrView(_captured_build_log, _captured_build_log_length);
        } else {
            ScopedLogger mute(logger_muted);
            result = cmd.end_build(false);
        }
        cmd.clear();
        return result;
    };

    // First build creates the info file with the compiler which built the obj files
    {
        TEST_ASSERT(build(false));
        TEST_ASSERT(is_file_exists(info_path));

        StrBuilder content(get_global_allocator());
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(read_entire_file(info_path, content));
        compiler_name = first_line(content.to_string_view());
        TEST_ASSERT(compiler_name == StrView(get_compiler_name(get_compiler(), true)));
    }

    // An alien compiler name in the info file must force a full rebuild and purge the obj files of the other compiler
    {
        const StrView foreign = StrView("definitely_not_a_compiler\n");
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(write_to_file(info_path, foreign.data, foreign.size));
        TEST_ASSERT(write_to_file(stale_obj, "not an object file", sizeof("not an object file") - 1));
        TEST_ASSERT(write_to_file(stale_file, "not a build file", sizeof("not a build file") - 1));
        TEST_ASSERT(is_file_exists(stale_obj));
        TEST_ASSERT(is_file_exists(stale_file));
    }

    {
        TEST_ASSERT(build(true));
        StrView log = captured_log;
        TEST_ASSERT(log.contains(StrView("Rebuilding: test_build_info/main.cpp")));
        TEST_ASSERT(log.contains(StrView("Rebuilding: test_build_info/helper.cpp")));

        ScopedLogger mute(logger_muted);
        TEST_ASSERT(!is_file_exists(stale_obj)); // from the foreign build, must be purged
        TEST_ASSERT(!is_file_exists(stale_file)); // clean_output_folder purges every stale output file
        TEST_ASSERT(is_file_exists(main_obj));
        TEST_ASSERT(is_file_exists(helper_obj));

        StrBuilder content(get_global_allocator());
        TEST_ASSERT(read_build_info_compiler(info_path, content) == compiler_name);
    }

    // With a matching info file an untouched build must not rebuild anything
    {
        TEST_ASSERT(build(true));
        StrView log = captured_log;
        TEST_ASSERT(log.contains(StrView("Everything is up to date")));
        TEST_ASSERT(!log.contains(StrView("Rebuilding:")));
    }

    // An empty info file is as useless as a missing one: full rebuild
    {
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(write_to_file(info_path, "", 0));
        TEST_ASSERT(is_file_exists(info_path));
    }

    {
        TEST_ASSERT(build(true));
        StrView log = captured_log;
        TEST_ASSERT(log.contains(StrView("Rebuilding: test_build_info/main.cpp")));
        TEST_ASSERT(log.contains(StrView("Rebuilding: test_build_info/helper.cpp")));

        StrBuilder content(get_global_allocator());
        ScopedLogger mute(logger_muted);
        TEST_ASSERT(read_build_info_compiler(info_path, content) == compiler_name);
    }
    return true;
}

namespace {
    char _captured_text[256] = {};
    usize _captured_text_length = 0;

    void logger_capture_text(LogLevel level, const char* const format, va_list args)
    {
        UNUSED(level);
        const usize capacity = sizeof(_captured_text) - _captured_text_length;
        const int written = vsnprintf(_captured_text + _captured_text_length, capacity, format, args);
        if (written > 0) _captured_text_length += (usize)written;
    }
}

TEST(test_ezbuild_report_error_min_level) {
    // report_error() prints the OS text as LOG_EMPTY after the LOG_ERROR message, and on unix it appends
    // the line break as LOG_EMPTY too. The minimum level must not cut them out of a printed error
    FileHandle handle = INVALID_FILE_HANDLE;
    ScopedLogger capture(logger_capture_text);
    {
        _captured_text_length = 0;
        ScopedLogMinLevel only_errors(LOG_ERROR);
        TEST_ASSERT(!open_file(StrView("ezbuild_missing_file_which_does_not_exist"), handle));

        StrView captured(_captured_text, _captured_text_length);
        TEST_ASSERT(captured.contains(StrView("Could not open file")));
        TEST_ASSERT(captured.contains('\n')); // came from the OS text or from the report line break, not from the message itself
    }

    {
        _captured_text_length = 0;
        ScopedLogMinLevel silence(LOG_DISABLE);
        TEST_ASSERT(!open_file(StrView("ezbuild_missing_file_which_does_not_exist"), handle));
        TEST_ASSERT(_captured_text_length == 0);
    }

    _captured_text_length = 0;
    log_info("level was restored");
    TEST_ASSERT(_captured_text_length > 0);
    return true;
}

void register_ezbuild_tests(TestRunner& runner)
{
    runner.run_all(_tests);
}
