/**************************************************************************/
/* test_queue.cpp                                                         */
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
 * @file test_queue.cpp
 * @brief Tests the runtime's queue and its memory over the host backend.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include <SushiSYCL/host/host_backend.hpp>

#include <gtest/gtest.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/submission/in_order_queue.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>
#include <SushiSYCL/usm/usm_heap.hpp>

#include "gate_kernel.hpp"
#include "host_launch.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Returns a queue of the host device of @p context.
    std::unique_ptr<InOrderQueue> queue_of(Context& context, MarkerTiming timing)
    {
        return InOrderQueue::create(context, SushiSYCL::HostBackend::HostBackend::K_NUMBER, timing)
            .value();
    }

    /// @brief Issues @p kernel for one item on @p queue.
    template <typename Kernel>
    Status issue_once(InOrderQueue& queue, const Kernel& kernel)
    {
        const KernelLaunch launch = launch_of(kernel, K_ONE_ITEM);
        return queue.issue(LaunchCommand{launch});
    }

    /// @brief Is a kernel that counts itself, without an atomic count when it is alone.
    struct Count
    {
            int* count;

            void operator()(std::uint64_t, std::uint64_t, std::uint64_t) const
            {
                ++*count;
            }
    };

    /// @brief Is a kernel that counts itself for threads that read the count.
    struct CountForAll
    {
            std::atomic<int>* count;

            void operator()(std::uint64_t, std::uint64_t, std::uint64_t) const
            {
                count->fetch_add(1);
            }
    };
} // namespace

TEST(Medium_HostQueue, PassesItsOrderToAnotherQueueThroughMarks)
{
    const std::unique_ptr<Context> context = open_host(3);
    const std::array queues{queue_of(*context, MarkerTiming::Untimed),
                            queue_of(*context, MarkerTiming::Untimed)};
    std::optional<Mark> last;
    int count = 0;
    for (std::size_t step = 0; step < 2000; ++step)
    {
        // Two kernels at once would lose a count, and ThreadSanitizer would see them.
        InOrderQueue& queue = *queues[step % 2];
        if (last)
        {
            queue.after(*last);
        }
        ASSERT_EQ(issue_once(queue, Count{&count}), Status::Ok);
        last = queue.mark().value();
    }
    EXPECT_EQ(last->wait(), Status::Ok);
    EXPECT_EQ(count, 2000);
}

TEST(Medium_HostQueue, LetsOtherThreadsWaitForItsMarksAndDropThem)
{
    const std::unique_ptr<Context> context = open_host(2);
    const auto queue = queue_of(*context, MarkerTiming::Untimed);
    std::atomic<int> count{0};
    std::atomic<int> early{0};
    {
        std::vector<std::jthread> threads;
        for (int thread = 0; thread < 8; ++thread)
        {
            std::vector<Mark> marks;
            for (int step = 0; step < 100; ++step)
            {
                ASSERT_EQ(issue_once(*queue, CountForAll{&count}), Status::Ok);
                marks.push_back(queue->mark().value());
            }
            threads.emplace_back(
                [marks = std::move(marks), &count, &early]() mutable
                {
                    for (Mark& mark : marks)
                    {
                        const Mark own = std::move(mark);
                        const bool is_ok = own.wait() == Status::Ok;
                        early += !is_ok || count < static_cast<int>(own.sequence());
                    }
                });
        }
    }
    EXPECT_EQ(early, 0);
    EXPECT_EQ(queue->finish(), Status::Ok);
    EXPECT_EQ(count, 800);
}

TEST(Medium_HostQueue, MeasuresTheTimeBetweenItsMarks)
{
    const std::unique_ptr<Context> context = open_host(1);
    const auto queue = queue_of(*context, MarkerTiming::Timed);
    int count = 0;
    const Mark start = queue->mark().value();
    ASSERT_EQ(issue_once(*queue, Count{&count}), Status::Ok);
    const Mark end = queue->mark().value();
    ASSERT_EQ(end.wait(), Status::Ok);
    EXPECT_GE(end.elapsed_since(start).value().count(), 0);
}

TEST(Medium_HostQueue, FreesMemoryBehindTheKernelThatUsesIt)
{
    const std::unique_ptr<Context> context = open_host(1);
    UsmHeap heap(*context);
    const auto queue = queue_of(*context, MarkerTiming::Untimed);
    void* const pointer = heap.allocate_on(*queue, MemoryKind::Shared, 64, 0).value();
    std::atomic<bool> is_open{false};
    ASSERT_EQ(issue_once(*queue, Gate{&is_open}), Status::Ok);
    ASSERT_EQ(heap.release_on(*queue, MemoryKind::Shared, pointer), Status::Ok);
    heap.collect();
    EXPECT_TRUE(heap.describe(pointer));
    open(is_open);
    ASSERT_EQ(queue->finish(), Status::Ok);
    heap.collect();
    EXPECT_FALSE(heap.describe(pointer));
}

TEST(Medium_HostQueue, SkipsTheKernelsBehindALaunchTheDeviceRefuses)
{
    const SushiLog::LogCapture capture;
    const std::unique_ptr<Context> context = open_host(1);
    const auto queue = queue_of(*context, MarkerTiming::Untimed);
    int count = 0;
    const Count kernel{&count};
    KernelLaunch grouped = launch_of(kernel, K_ONE_ITEM);
    grouped.local_range = {1, 1, 1};
    EXPECT_EQ(queue->issue(LaunchCommand{grouped}), Status::Unsupported);
    EXPECT_EQ(issue_once(*queue, kernel), Status::Unsupported);
    EXPECT_EQ(queue->finish(), Status::Unsupported);
    EXPECT_EQ(issue_once(*queue, kernel), Status::Ok);
    EXPECT_EQ(queue->finish(), Status::Ok);
    EXPECT_EQ(count, 1);
}
