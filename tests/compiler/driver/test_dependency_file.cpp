/**************************************************************************/
/* test_dependency_file.cpp                                               */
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
 * @file test_dependency_file.cpp
 * @brief Tests that a build system sees the files of every pass and none of the driver's own.
 * @author Mustafa Garip
 * @see tests/compiler/driver/README.md
 */

#include <SushiSYCL/driver/dependency_file.hpp>

#include <gtest/gtest.h>

using SushiSYCL::Compiler::merge_dependencies;

TEST(Small_DependencyFile, AddsWhatTheDevicePassesReadAndListsAFileOnce)
{
    EXPECT_EQ(merge_dependencies("a.o: a.cpp \\\n  one.hpp\n", {"a.o: a.cpp one.hpp gpu.hpp\n"},
                                 ".sushisycl"),
              "a.o: \\\n  a.cpp \\\n  one.hpp \\\n  gpu.hpp\n");
}

TEST(Small_DependencyFile, LeavesTheDriversTemporaryFilesOut)
{
    EXPECT_EQ(merge_dependencies("a.o: a.cpp a.o.sushisycl/integration.hpp \\\n"
                                 "  a.o.sushisycl/device.image one.hpp\n",
                                 {}, ".sushisycl"),
              "a.o: \\\n  a.cpp \\\n  one.hpp\n");
}

TEST(Small_DependencyFile, KeepsSpacesAndDriveLettersInPaths)
{
    EXPECT_EQ(merge_dependencies("C:/out/a.o: C:/my\\ code/a.cpp \\\r\n  D:\\x\\one.hpp\r\n", {},
                                 ".sushisycl"),
              "C:/out/a.o: \\\n  C:/my\\ code/a.cpp \\\n  D:\\x\\one.hpp\n");
}

TEST(Small_DependencyFile, GivesEveryHeaderAnEmptyRuleWhenTheHostHasThem)
{
    EXPECT_EQ(merge_dependencies("a.o: a.cpp one.hpp\none.hpp:\n", {"a.o: a.cpp gpu.hpp\n"},
                                 ".sushisycl"),
              "a.o: \\\n  a.cpp \\\n  one.hpp \\\n  gpu.hpp\none.hpp:\ngpu.hpp:\n");
}
