/**************************************************************************/
/* test_printed_plugin_report.cpp                                         */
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
 * @file test_printed_plugin_report.cpp
 * @brief Tests what the program prints about plugins.
 * @author Mustafa Garip
 * @see tests/applications/sushisycl_cxx/README.md
 */

#include "printed_plugin_report.hpp"

#include <gtest/gtest.h>

#include <sstream>

TEST(Small_PrintedPluginReport, PrintsOneNoteForAPluginThatIsLeftOutAndNoneForALoadedOne)
{
    std::ostringstream notes;
    SushiSYCL::Compiler::PrintedPluginReport report(notes);

    report.loaded("cuda", "sushisycl_backend_cuda.dll");
    report.left_out("the plugin x gave no backend; left out");

    EXPECT_EQ(notes.str(), "sushisycl++: note: the plugin x gave no backend; left out\n");
}
