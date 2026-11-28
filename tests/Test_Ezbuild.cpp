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

void register_ezbuild_tests(TestRunner& runner)
{
    runner.run_all(_tests);
}
