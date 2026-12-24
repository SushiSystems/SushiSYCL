/**************************************************************************/
/* test_refusals.cpp                                                      */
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
 * @file test_refusals.cpp
 * @brief Tests that a kernel ends the program when it asks for what the host lacks.
 * @author Mustafa Garip
 * @see tests/backend/work_group_runner/README.md
 */

#include <gtest/gtest.h>

#include <SushiSYCL/target_contract/work_item_place.hpp>
#include <SushiSYCL/target_host/host_target.hpp>

#include "../group_runs.hpp"

TEST(Medium_GroupRefusalsDeathTest, NameTheOperationThatWasRefused)
{
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    SushiSYCL::HostBackend::WorkGroupRunner runner;
    const auto ask_for_too_much = [](const SushiSYCL::WorkItemPlace&)
    {
        SushiSYCL::TargetHost::HostTarget::refuse("joint_matrix_mad");
    };
    EXPECT_DEATH(run_groups(runner, {{1, 1, 1}}, ask_for_too_much), "called joint_matrix_mad");
}
