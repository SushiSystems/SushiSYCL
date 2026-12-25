/**************************************************************************/
/* test_held_launch.cpp                                                   */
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
 * @file test_held_launch.cpp
 * @brief Tests that a held launch owns its kernel object.
 * @author Mustafa Garip
 * @see tests/runtime/submission/README.md
 */

#include <SushiSYCL/submission/held_launch.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <utility>

#include <SushiSYCL/backend_interface/own_object.hpp>
#include <SushiSYCL/recording_backend/recording.hpp>
#include <SushiSYCL/recording_backend/recording_stream.hpp>

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Is a kernel object with a larger alignment than `new` gives by itself.
    struct alignas(64) WideKernel
    {
            std::uint64_t number = 0;
    };

    /// @brief Reads the kernel object of the launch it gets.
    class ReadingStream final : public OwnObject<ReadingStream, Stream>
    {
        public:
            Status launch(const KernelLaunch& launch) override
            {
                number = static_cast<const WideKernel*>(launch.argument)->number;
                is_aligned =
                    reinterpret_cast<std::uintptr_t>(launch.argument) % alignof(WideKernel) == 0;
                return Status::Ok;
            }

            Status copy(void*, const void*, std::size_t) override
            {
                return Status::Unsupported;
            }

            Status copy_strided(const StridedCopy&) override
            {
                return Status::Unsupported;
            }

            Status set(void*, SetPattern, std::size_t) override
            {
                return Status::Unsupported;
            }

            Status wait_for(const Marker&) override
            {
                return Status::Unsupported;
            }

            Status record(Marker&) override
            {
                return Status::Unsupported;
            }

            Status synchronise() override
            {
                return Status::Ok;
            }

            std::uint64_t number = 0;
            bool is_aligned = false;
    };
} // namespace

TEST(Small_HeldLaunch, HasTheKernelObjectAfterTheCallersIsGone)
{
    WideKernel kernel{42};
    KernelLaunch launch;
    launch.argument = &kernel;
    launch.argument_size = sizeof(kernel);
    launch.argument_alignment = alignof(WideKernel);
    HeldLaunch held(launch);
    kernel.number = 0;
    const HeldLaunch moved = std::move(held);
    ReadingStream stream;
    EXPECT_EQ(moved.run(stream), Status::Ok);
    EXPECT_EQ(stream.number, 42U);
    EXPECT_TRUE(stream.is_aligned);
}

TEST(Small_HeldLaunch, HoldsAKernelWithoutAnObject)
{
    SushiSYCL::RecordingBackend::Recording recording;
    SushiSYCL::RecordingBackend::RecordingStream stream(recording);
    KernelLaunch launch;
    launch.global_range = {1, 1, 3};
    EXPECT_EQ(HeldLaunch(launch).run(stream), Status::Ok);
    EXPECT_EQ(recording.calls.front(), "launch 3");
}
