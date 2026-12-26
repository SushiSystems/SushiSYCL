/**************************************************************************/
/* test_host_target.cpp                                                   */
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
 * @file test_host_target.cpp
 * @brief Tests which name the host target answers to.
 * @author Mustafa Garip
 * @see tests/compiler/host_target/README.md
 */

#include <SushiSYCL/host_target/host_target.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiSYCL/driver/machine_devices.hpp>

using SushiSYCL::Compiler::HostTarget;

using Names = std::vector<std::string>;

TEST(Small_HostTarget, ClaimsItsOwnSpellingAndNoOtherName)
{
    const HostTarget target;

    EXPECT_TRUE(target.claims("host"));
    EXPECT_TRUE(target.claims(target.spelling()));
    EXPECT_FALSE(target.claims("hos"));
    EXPECT_FALSE(target.claims("host2"));
    EXPECT_FALSE(target.claims(""));
}

TEST(Small_HostTarget, IsPartOfEveryMachine)
{
    EXPECT_EQ(HostTarget().portable_names(), Names{"host"});
    EXPECT_EQ(HostTarget().names_on({}), Names{"host"});
}
