/**************************************************************************/
/* test_kernel_names.cpp                                                  */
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
 * @file test_kernel_names.cpp
 * @brief Checks which kernel a name finds.
 * @author Mustafa Garip
 * @see tests/runtime/kernel_registry/README.md
 */

#include <SushiSYCL/kernel_registry/kernel_names.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiSYCL/kernel_slots/kernel_slot.hpp>
#include <SushiSYCL/kernel_slots/named_kernel.hpp>

using SushiSYCL::Status;
using namespace SushiSYCL::Runtime;

namespace
{
    /// @brief Names two sources by their addresses.
    constexpr char K_SOURCES[2] = {};

    /// @brief Holds two kernels of one name in two sources, and one of another.
    class Small_KernelNames : public ::testing::Test
    {
        protected:
            void SetUp() override
            {
                ASSERT_EQ(names_.add(first_), Status::Ok);
                ASSERT_EQ(names_.add(second_), Status::Ok);
                ASSERT_EQ(names_.add(other_), Status::Ok);
            }

            KernelSlot slots_[3] = {{"fill", &K_SOURCES[0], nullptr, {}},
                                    {"fill", &K_SOURCES[1], nullptr, {}},
                                    {"scale", &K_SOURCES[1], nullptr, {}}};
            NamedKernel first_{"Fill", &slots_[0]};
            NamedKernel second_{"Fill", &slots_[1]};
            NamedKernel other_{"Scale", &slots_[2]};
            KernelNames names_;
    };
} // namespace

TEST_F(Small_KernelNames, FindTheKernelOfTheSourceThatAsks)
{
    EXPECT_EQ(names_.find("Fill", &K_SOURCES[0]).value(), &first_);
    EXPECT_EQ(names_.find("Fill", &K_SOURCES[1]).value(), &second_);
}

TEST_F(Small_KernelNames, FindAKernelOfAnotherSourceWhenTheSourceHasNone)
{
    EXPECT_EQ(names_.find("Scale", &K_SOURCES[0]).value(), &other_);
    // Another string with the same characters names the same kernel.
    EXPECT_EQ(names_.find(std::string("Sca") + "le", nullptr).value(), &other_);
}

TEST_F(Small_KernelNames, FindNothingUnderANameNobodyGave)
{
    EXPECT_EQ(names_.find("Copy", &K_SOURCES[0]).status(), Status::Unsupported);
}

TEST_F(Small_KernelNames, ForgetWhatWasTakenOff)
{
    names_.remove(second_);
    names_.remove(second_);
    EXPECT_EQ(names_.find("Fill", &K_SOURCES[1]).value(), &first_);
    EXPECT_EQ(names_.all(), (std::vector<const NamedKernel*>{&first_, &other_}));
}
