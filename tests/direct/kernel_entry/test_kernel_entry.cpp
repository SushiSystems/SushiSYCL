/**************************************************************************/
/* test_kernel_entry.cpp                                                  */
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
 * @file test_kernel_entry.cpp
 * @brief Tests what the entry point of a kernel hands to the receiver of the launch.
 * @author Mustafa Garip
 * @see tests/direct/kernel_entry/README.md
 */

#include <SushiSYCL/kernel_entry/kernel_entry.hpp>

#include <gtest/gtest.h>

#include <cstdint>

#include "language_mode.hpp"

/// @brief Names the kernel of the first test.
class EnteredKernel;

/// @brief Names the kernel of the second test.
class RefusedKernel;

namespace
{
    /// @brief Writes its number, aligned as no other type is.
    struct alignas(32) WriteNumber
    {
            static constexpr bool K_HAS_WORK_GROUPS = false;

            void operator()(std::uint64_t, std::uint64_t, std::uint64_t) const
            {
                *destination = number;
            }

            int* destination;
            int number;
    };

    /// @brief Runs one item of the launch and copies the request to where @p commands points.
    SushiSYCL::Status run_one_item(void* commands, const SushiSYCL::LaunchRequest& request)
    {
        request.kernel->host_kernel->run_range(request.argument, {{1, 1, 1}, 0, 1});
        *static_cast<SushiSYCL::LaunchRequest*>(commands) = request;
        return SushiSYCL::Status::Ok;
    }

    /// @brief Refuses every launch.
    SushiSYCL::Status refuse(void* /*commands*/, const SushiSYCL::LaunchRequest& /*request*/)
    {
        return SushiSYCL::Status::OutOfHostMemory;
    }
} // namespace

TEST(Small_KernelEntry, SY_IN_MODE(HandsTheReceiverTheKernelWithItsCaptures))
{
    int written = 0;
    SushiSYCL::LaunchRequest size;
    size.global_size = {{2, 3, 4}};
    SushiSYCL::LaunchRequest got;
    SushiSYCL::KernelEntry entry(&got, &run_one_item, size);
    entry.enter<EnteredKernel>(WriteNumber{&written, 42});
    EXPECT_EQ(entry.status(), SushiSYCL::Status::Ok);
    EXPECT_EQ(written, 42);
    EXPECT_STREQ(got.kernel->name, "_ZTS13EnteredKernel");
    EXPECT_EQ(got.argument_size, sizeof(WriteNumber));
    EXPECT_EQ(got.argument_alignment, 32U);
    EXPECT_EQ(got.global_size.counts[1], 3U);
}

TEST(Small_KernelEntry, SY_IN_MODE(ReturnsWhatTheReceiverAnswered))
{
    SushiSYCL::KernelEntry entry(nullptr, &refuse, {});
    entry.enter<RefusedKernel>(WriteNumber{nullptr, 0});
    EXPECT_EQ(entry.status(), SushiSYCL::Status::OutOfHostMemory);
}
