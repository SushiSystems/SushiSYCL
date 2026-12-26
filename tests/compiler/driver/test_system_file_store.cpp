/**************************************************************************/
/* test_system_file_store.cpp                                             */
/**************************************************************************/
/*                          This file is part of:                         */
/*                                SushiSYCL                               */
/*                https://github.com/SushiSystems/SushiSYCL               */
/*                         https://sushisystems.io                        */
/**************************************************************************/
/* Copyright (c) 2026-present Mustafa Garip & Sushi Systems               */
/*                                                                        */
/* Licensed under the Apache License, Version 2.0 (the "License"); you    */
/* may not use this file except in compliance with the License. You may   */
/* obtain a copy of the License at                                        */
/*                                                                        */
/*     https://www.apache.org/licenses/LICENSE-2.0                        */
/*                                                                        */
/* Unless required by applicable law or agreed to in writing, software    */
/* distributed under the License is distributed on an "AS IS" BASIS,      */
/* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or        */
/* implied. See the License for the specific language governing           */
/* permissions and limitations under the License.                         */
/**************************************************************************/

/**
 * @file test_system_file_store.cpp
 * @brief Tests files and folders on the disk, reached by UTF-8 paths.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/system_file_store.hpp>

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>

using SushiSYCL::Compiler::SystemFileStore;

/// @brief Gives each test a folder of its own with a name outside ASCII.
class Medium_SystemFileStore : public testing::Test
{
    protected:
        /// @brief Names the folder after the test, so that two tests never share one.
        Medium_SystemFileStore()
            : folder_(testing::TempDir() + "sushisycl_ş漢_" +
                      testing::UnitTest::GetInstance()->current_test_info()->name())
        {
        }

        ~Medium_SystemFileStore() override
        {
            store_.remove_folder(folder_);
        }

        std::string folder_;    /**< The folder of the test. */
        SystemFileStore store_; /**< The store under test. */
};

TEST_F(Medium_SystemFileStore, ReadsEveryByteItWrote)
{
    const std::string bytes("a\r\nb\0c\n", 7);

    ASSERT_TRUE(store_.create_folder(folder_ + "/inner"));
    EXPECT_TRUE(store_.write(folder_ + "/inner/x", bytes));
    EXPECT_EQ(store_.read(folder_ + "/inner/x"), bytes);
}

TEST_F(Medium_SystemFileStore, MovesAFileOverAnother)
{
    ASSERT_TRUE(store_.create_folder(folder_));
    ASSERT_TRUE(store_.write(folder_ + "/from", "new"));
    ASSERT_TRUE(store_.write(folder_ + "/to", "old"));

    EXPECT_TRUE(store_.move(folder_ + "/from", folder_ + "/to"));
    EXPECT_EQ(store_.read(folder_ + "/to"), "new");
    EXPECT_EQ(store_.read(folder_ + "/from"), std::nullopt);
}

TEST_F(Medium_SystemFileStore, SaysThatAMissingFileWasNotMoved)
{
    ASSERT_TRUE(store_.create_folder(folder_));
    EXPECT_FALSE(store_.move(folder_ + "/no-such-file", folder_ + "/to"));
}

TEST_F(Medium_SystemFileStore, EmptiesAFolderThatIsAlreadyThere)
{
    ASSERT_TRUE(store_.create_folder(folder_));
    ASSERT_TRUE(store_.write(folder_ + "/x", "old"));

    EXPECT_TRUE(store_.create_folder(folder_));
    EXPECT_EQ(store_.read(folder_ + "/x"), std::nullopt);
}

TEST_F(Medium_SystemFileStore, KeepsAFileBehindAPathLongerThanWindowsTakes)
{
    const std::string folder =
        folder_ + "/" + std::string(100, 'a') + "/" + std::string(100, 'b') + "/" +
        std::string(100, 'c');

    ASSERT_TRUE(store_.create_folder(folder));
    EXPECT_TRUE(store_.write(folder + "/x", "text"));
    EXPECT_EQ(store_.read(folder + "/x"), "text");
}

TEST_F(Medium_SystemFileStore, NamesAFileBehindALongPathForAProgramThatTakesNone)
{
    const std::string folder = folder_ + "/" + std::string(200, 'a') + "/" + std::string(100, 'b');
    ASSERT_TRUE(store_.create_folder(folder));
    ASSERT_TRUE(store_.write(folder + "/x", "text"));

    const std::string name = store_.path_for_tools(folder + "/x");
    std::ifstream file(std::filesystem::path(std::u8string(name.begin(), name.end())));

    EXPECT_TRUE(file.is_open());
}

TEST_F(Medium_SystemFileStore, LeavesAShortPathAsItIs)
{
    EXPECT_EQ(store_.path_for_tools("folder/x"), "folder/x");
}

TEST_F(Medium_SystemFileStore, SaysThatAFileInNoFolderWasNotWritten)
{
    EXPECT_FALSE(store_.write(folder_ + "/no-such-folder/x", "text"));
    EXPECT_EQ(store_.read(folder_ + "/no-such-folder/x"), std::nullopt);
}
