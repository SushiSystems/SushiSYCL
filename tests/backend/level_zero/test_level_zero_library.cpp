/**************************************************************************/
/* test_level_zero_library.cpp                                            */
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
 * @file test_level_zero_library.cpp
 * @brief Tests that a machine without Level Zero is told apart from one with it.
 * @author Mustafa Garip
 * @see tests/backend/level_zero/README.md
 */

#include <SushiSYCL/level_zero/level_zero_library.hpp>

#include <gtest/gtest.h>

TEST(Medium_LevelZeroLibrary, ReturnsLevelZeroOrSaysWhyThereIsNone)
{
    const auto loaded = SushiSYCL::LevelZeroBackend::load_level_zero_api();
    EXPECT_NE(loaded.table == nullptr, loaded.problem.empty());
}
