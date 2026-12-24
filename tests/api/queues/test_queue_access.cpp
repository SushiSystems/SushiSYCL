/**************************************************************************/
/* test_queue_access.cpp                                                  */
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
 * @file test_queue_access.cpp
 * @brief Tests the calls through which a program gives commands to the library.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/queue_access.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/events/shared_queue_access.hpp>
#include <SushiSYCL/external_resources/external_semaphore.hpp>
#include <SushiSYCL/kernel_slots/kernel_slot.hpp>
#include <SushiSYCL/target_host/host_kernel.hpp>

#include "api/shared_queue/recorded_shared_queue.hpp"
#include "runtime/external_resources/written_semaphores.hpp"

using SushiSYCL::LaunchRequest;
using SushiSYCL::Status;
using namespace SushiSYCL::Api;

namespace
{
    /// @brief Holds a queue of the default device for the length of a test.
    class Medium_QueueAccess : public ::testing::Test
    {
        protected:
            void SetUp() override
            {
                DeviceHandle device = nullptr;
                ASSERT_EQ(find_default_device(device), Status::Ok);
                ASSERT_EQ(create_queue(device, {true, false},
                                       {nullptr,
                                        [](void*)
                                        {
                                        },
                                        nullptr},
                                       queue_),
                          Status::Ok);
            }

            void TearDown() override
            {
                release_queue(*queue_);
            }

            SharedQueue* queue_ = nullptr;
            EventTicket ticket_;
            CommandTimes* times_ = nullptr;
    };

    /// @brief Adds one to the number it points to.
    struct AddOne
    {
            void operator()(std::uint64_t, std::uint64_t, std::uint64_t column) const
            {
                ++numbers[column];
            }

            int* numbers;
    };
} // namespace

TEST_F(Medium_QueueAccess, LaunchesAKernelTheHostHasCodeFor)
{
    std::array<int, 100> numbers{};
    AddOne kernel{numbers.data()};
    SushiSYCL::Runtime::KernelSlot slot{
        "add one", &slot, &SushiSYCL::TargetHost::K_RANGE_KERNEL<AddOne>, {}};
    LaunchRequest request;
    request.kernel = &slot;
    request.argument = &kernel;
    request.argument_size = sizeof(kernel);
    request.argument_alignment = alignof(AddOne);
    request.global_size = {{1, 1, numbers.size()}};
    ASSERT_EQ(issue_launch(*queue_, request, {}, ticket_, times_), Status::Ok);
    ASSERT_EQ(wait_for_event(*queue_, ticket_), Status::Ok);
    EXPECT_EQ(numbers.front(), 1);
    EXPECT_EQ(numbers.back(), 1);
}

TEST_F(Medium_QueueAccess, RefusesAKernelWithoutCodeForTheDeviceAndSaysSo)
{
    const SushiLog::LogCapture capture;
    SushiSYCL::Runtime::KernelSlot slot{"no code", &slot, nullptr, {}};
    LaunchRequest request;
    request.kernel = &slot;
    EXPECT_EQ(issue_launch(*queue_, request, {}, ticket_, times_), Status::Unsupported);
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST_F(Medium_QueueAccess, RefusesWorkGroupsThatDoNotDivideTheRange)
{
    SushiSYCL::Runtime::KernelSlot slot{
        "no groups", &slot, &SushiSYCL::TargetHost::K_RANGE_KERNEL<AddOne>, {}};
    LaunchRequest request;
    request.kernel = &slot;
    request.global_size = {{1, 1, 10}};
    request.local_size = {{1, 1, 4}};
    EXPECT_EQ(issue_launch(*queue_, request, {}, ticket_, times_), Status::InvalidGroupSize);
}

TEST_F(Medium_QueueAccess, WritesAnElementOverAndOver)
{
    std::array<std::uint16_t, 5> numbers{};
    ASSERT_EQ(issue_set(*queue_, numbers.data(), {0x1234, 2}, 4, {}, ticket_, times_), Status::Ok);
    ASSERT_EQ(wait_for_queue(*queue_), Status::Ok);
    EXPECT_EQ(numbers, (std::array<std::uint16_t, 5>{0x1234, 0x1234, 0x1234, 0x1234, 0}));
}

TEST_F(Medium_QueueAccess, RunsAndDestroysTheTaskOfARequest)
{
    struct Counts
    {
            int runs = 0;
            int ends = 0;
    } counts;
    const HostTaskRequest request{&counts,
                                  [](void* data) noexcept
                                  {
                                      ++static_cast<Counts*>(data)->runs;
                                  },
                                  [](void* data) noexcept
                                  {
                                      ++static_cast<Counts*>(data)->ends;
                                  }};
    ASSERT_EQ(issue_host_task(*queue_, request, {}, ticket_, times_), Status::Ok);
    ASSERT_EQ(wait_for_event(*queue_, ticket_), Status::Ok);
    EXPECT_EQ(counts.runs, 1);
    EXPECT_EQ(counts.ends, 1);
}

TEST_F(Medium_QueueAccess, NamesABarrier)
{
    ASSERT_EQ(issue_barrier(*queue_, BarrierKind::BehindEverything, {}, ticket_, times_),
              Status::Ok);
    EXPECT_EQ(ticket_.submission, 1U);
    EXPECT_EQ(wait_for_event(*queue_, ticket_), Status::Ok);
}

TEST_F(Medium_QueueAccess, NamesACommandWithoutWork)
{
    ASSERT_EQ(issue_nothing(*queue_, {}, ticket_, times_), Status::Ok);
    EXPECT_EQ(ticket_.submission, 1U);
    EXPECT_EQ(wait_for_event(*queue_, ticket_), Status::Ok);
}

TEST(Small_QueueAccess, GivesASemaphoreToTheDeviceInItsPlace)
{
    WrittenSemaphores semaphores;
    RecordedSharedQueue queue(QueueOrder::InOrder);
    queue.context().offer<SushiSYCL::Runtime::ExternalSemaphoreCapability>(semaphores);
    EventTicket ticket;
    CommandTimes* times = nullptr;
    EXPECT_TRUE(runs_in_order(*queue));
    ASSERT_EQ(issue_semaphore(*queue, {SemaphoreAction::Wait, 7, 3}, {}, ticket, times),
              Status::Ok);
    ASSERT_EQ(issue_semaphore(*queue, {SemaphoreAction::Signal, 7, 4}, {}, ticket, times),
              Status::Ok);
    EXPECT_EQ(ticket.submission, 2U);
    EXPECT_EQ(semaphores.uses, (std::vector<std::string>{"wait 7 3", "signal 7 4"}));
}

TEST(Small_QueueAccess, RefusesASemaphoreOnADeviceWithoutThem)
{
    const RecordedSharedQueue queue(QueueOrder::InOrder);
    EventTicket ticket;
    CommandTimes* times = nullptr;
    EXPECT_EQ(issue_semaphore(*queue, {SemaphoreAction::Wait, 7, 0}, {}, ticket, times),
              Status::Unsupported);
}
