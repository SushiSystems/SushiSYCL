/**************************************************************************/
/* test_kernel_access.cpp                                                 */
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
 * @file test_kernel_access.cpp
 * @brief Checks the library's answers about the kernels of the program.
 * @author Mustafa Garip
 * @see tests/api/kernel_bundles/README.md
 */

#include <SushiSYCL/kernel_bundles/kernel_access.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "host_only_kernel.hpp"

using SushiSYCL::Status;
using SushiSYCL::KernelBundlesTests::ListedKernels;
using SushiSYCL::Runtime::KernelFacts;
using namespace SushiSYCL::Api;

namespace
{
    /// @brief Lists two kernels and finds the host device.
    class Medium_KernelAccess : public ::testing::Test
    {
        protected:
            void SetUp() override
            {
                std::size_t count = 0;
                ASSERT_EQ(count_devices(count), Status::Ok);
                for (std::size_t position = 0; position < count; ++position)
                {
                    DeviceHandle device = nullptr;
                    ASSERT_EQ(device_at(position, device), Status::Ok);
                    if (identify_device(device).kind == ProcessorKind::Cpu)
                    {
                        host_ = device;
                    }
                }
                ASSERT_NE(host_, nullptr);
                ASSERT_EQ(find_kernel("HostOnly", &kernels_, compiled_), Status::Ok);
                ASSERT_EQ(find_kernel("NoCode", &kernels_, bare_), Status::Ok);
            }

            ListedKernels kernels_;
            DeviceHandle host_ = nullptr;
            KernelReference compiled_ = nullptr;
            KernelReference bare_ = nullptr;
    };
} // namespace

TEST_F(Medium_KernelAccess, FindsNoKernelUnderAnotherName)
{
    KernelReference kernel = compiled_;
    EXPECT_EQ(find_kernel("Other", &kernels_, kernel), Status::Unsupported);
    EXPECT_EQ(kernel, nullptr);
}

TEST_F(Medium_KernelAccess, ListsAsManyKernelsAsThereIsRoomFor)
{
    std::size_t count = 0;
    ASSERT_EQ(list_kernels({}, count), Status::Ok);
    ASSERT_GE(count, 2U);
    std::vector<KernelReference> kernels(count, nullptr);
    ASSERT_EQ(list_kernels({kernels.data(), kernels.size() - 1}, count), Status::Ok);
    EXPECT_EQ(count, kernels.size());
    // The fixture's two kernels came last.
    EXPECT_EQ(kernels[count - 2], compiled_);
    EXPECT_EQ(kernels[count - 1], nullptr);
    ASSERT_EQ(list_kernels({kernels.data(), kernels.size()}, count), Status::Ok);
    EXPECT_EQ(kernels[count - 1], bare_);
}

TEST_F(Medium_KernelAccess, LoadsOnlyAKernelWithCodeForTheDevice)
{
    EXPECT_EQ(load_kernel(compiled_, host_), Status::Ok);
    EXPECT_EQ(load_kernel(bare_, host_), Status::Unsupported);
}

TEST_F(Medium_KernelAccess, FillsWhatTheBackendLeavesOutFromTheDevice)
{
    std::uint64_t largest_group = 0;
    ASSERT_EQ(ask_number(host_, "max_work_group_size", largest_group), Status::Ok);
    KernelFacts facts;
    ASSERT_EQ(describe_kernel(compiled_, host_, facts), Status::Ok);
    EXPECT_EQ(facts.largest_group, largest_group);
    EXPECT_EQ(facts.largest_sub_group, 32U);
    EXPECT_EQ(facts.group_multiple, 32U);
    EXPECT_EQ(facts.private_bytes, 0U);
    EXPECT_EQ(describe_kernel(bare_, host_, facts), Status::Unsupported);
}

TEST_F(Medium_KernelAccess, CountsAGroupPerThreadOfTheHost)
{
    std::uint64_t threads = 0;
    std::uint64_t largest_group = 0;
    ASSERT_EQ(ask_number(host_, "max_compute_units", threads), Status::Ok);
    ASSERT_EQ(ask_number(host_, "max_work_group_size", largest_group), Status::Ok);
    std::uint64_t count = 0;
    ASSERT_EQ(count_groups_at_once(compiled_, host_, {{{1, 1, 4}}, 64}, count), Status::Ok);
    EXPECT_EQ(count, threads);
    ASSERT_EQ(count_groups_at_once(compiled_, host_, {{{1, 2, largest_group}}, 0}, count),
              Status::Ok);
    EXPECT_EQ(count, 0U);
    ASSERT_EQ(count_groups_at_once(bare_, host_, {{{1, 1, 4}}, 0}, count), Status::Ok);
    EXPECT_EQ(count, 0U);
}
