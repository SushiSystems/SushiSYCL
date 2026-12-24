/**************************************************************************/
/* test_temporary_files.cpp                                               */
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
 * @file test_temporary_files.cpp
 * @brief Tests how long the folder of a compile lives.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/temporary_files.hpp>

#include <gtest/gtest.h>

#include "../memory_files.hpp"

using SushiSYCL::Compiler::keeps_temporary_files;
using SushiSYCL::Compiler::TemporaryFiles;

TEST(Small_TemporaryFiles, DeletesTheFolderBesideTheObjectAtTheEnd)
{
    MemoryFiles files;
    {
        const TemporaryFiles folder(files, "out/a.o", false);
        EXPECT_TRUE(folder.is_ready());
        EXPECT_EQ(folder.path_of("x.ptx"), "out/a.o.sushisycl/x.ptx");
        EXPECT_EQ(files.folders, std::vector<std::string>{"out/a.o.sushisycl"});
    }
    EXPECT_TRUE(files.folders.empty());
}

TEST(Small_TemporaryFiles, LeavesAFolderTheUserAskedToKeep)
{
    MemoryFiles files;
    {
        const TemporaryFiles folder(files, "a.o", true);
    }
    EXPECT_EQ(files.folders.size(), 1U);
}

TEST(Small_TemporaryFiles, SaysThatTheFolderCouldNotBeCreated)
{
    MemoryFiles files;
    files.takes_folders = false;
    EXPECT_FALSE(TemporaryFiles(files, "a.o", false).is_ready());
}

TEST(Small_TemporaryFiles, KnowsTheOptionsThatKeepFiles)
{
    EXPECT_TRUE(keeps_temporary_files("-save-temps"));
    EXPECT_TRUE(keeps_temporary_files("--save-temps=obj"));
    EXPECT_FALSE(keeps_temporary_files("-save-stats"));
}
