/**************************************************************************/
/* test_profiling.cpp                                                     */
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
 * @file test_profiling.cpp
 * @brief Tests when the commands of a timed queue say they ran.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/queue.hpp>

#include <gtest/gtest.h>

#include <array>
#include <chrono>
#include <cstdint>
#include <future>
#include <utility>

#include "language_mode.hpp"

using sycl::event;
using sycl::queue;
using sycl::property::queue::enable_profiling;
using sycl::property::queue::in_order;

namespace profiling = sycl::info::event_profiling;

namespace
{
    /// @brief Holds the three times of a command.
    struct Period
    {
            /// @brief Asks @p command for them.
            explicit Period(const event& command)
                : submitted(command.get_profiling_info<profiling::command_submit>()),
                  started(command.get_profiling_info<profiling::command_start>()),
                  ended(command.get_profiling_info<profiling::command_end>())
            {
            }

            std::uint64_t submitted; /**< When the queue got it. */
            std::uint64_t started;   /**< When it began. */
            std::uint64_t ended;     /**< When it had ended. */
    };

    /// @brief Returns the time of the host's clock in nanoseconds.
    std::uint64_t now()
    {
        return static_cast<std::uint64_t>(
            std::chrono::nanoseconds(std::chrono::steady_clock::now().time_since_epoch()).count());
    }

    /// @brief Gives @p made @p task as a host task.
    template <typename Task>
    event run_on_host(queue& made, Task task)
    {
        return made.submit(
            [&](sycl::handler& group)
            {
                group.host_task(std::move(task));
            });
    }

    /// @brief Expects that asking @p command for a time throws `errc::invalid`.
    void expect_no_times(const event& command)
    {
        try
        {
            static_cast<void>(command.get_profiling_info<profiling::command_end>());
            ADD_FAILURE() << "the event has a time";
        }
        catch (const sycl::exception& refusal)
        {
            EXPECT_EQ(refusal.code(), sycl::errc::invalid);
        }
    }
} // namespace

TEST(Medium_QueueProfiling, SY_IN_MODE(GivesEveryCommandItsTimesInOrder))
{
    queue made{{enable_profiling{}, in_order{}}};
    std::array<int, 256> numbers{};
    std::array<int, 256> copies{};
    int* const all = numbers.data();
    const std::uint64_t before = now();
    const std::array<event, 5> commands{made.fill(all, 1, numbers.size()),
                                        made.parallel_for(numbers.size(),
                                                          [=](sycl::id<1> index)
                                                          {
                                                              all[index] += 1;
                                                          }),
                                        made.memcpy(copies.data(), all, sizeof(numbers)),
                                        made.memcpy(copies.data(), all, 0),
                                        run_on_host(made,
                                                    []
                                                    {
                                                    })};
    std::uint64_t last = before;
    for (const event& command : commands)
    {
        const Period period(command);
        EXPECT_GE(period.submitted, before);
        EXPECT_GE(period.started, period.submitted);
        EXPECT_GE(period.started, last);
        EXPECT_GE(period.ended, period.started);
        last = period.ended;
    }
    EXPECT_LE(last, now());
    EXPECT_EQ(copies.back(), 2);
}

TEST(Medium_QueueProfiling, SY_IN_MODE(CountsTheWorkAndNotTheWaitBeforeIt))
{
    queue made{enable_profiling{}};
    int number = 0;
    std::promise<void> began;
    std::promise<void> gate;
    const event blocked = run_on_host(made,
                                      [&began, &gate]
                                      {
                                          began.set_value();
                                          gate.get_future().wait();
                                      });
    const event filled = made.fill(&number, 1, 1, blocked);
    began.get_future().wait();
    const std::uint64_t opened = now();
    gate.set_value();
    const Period work(blocked);
    const Period fill(filled);
    EXPECT_LE(work.started, opened);
    EXPECT_GE(work.ended, opened);
    EXPECT_LE(fill.submitted, opened);
    EXPECT_GE(fill.started, work.ended);
    EXPECT_EQ(number, 1);
}

TEST(Medium_QueueProfiling, SY_IN_MODE(TimesACommandWithABuffer))
{
    queue made{enable_profiling{}};
    sycl::buffer<int, 1> numbers{sycl::range<1>(64)};
    const event written = made.submit(
        [&](sycl::handler& group)
        {
            const sycl::accessor all{numbers, group, sycl::write_only, sycl::no_init};
            group.parallel_for(numbers.get_range(),
                               [=](sycl::id<1> index)
                               {
                                   all[index] = 1;
                               });
        });
    const Period period(written);
    EXPECT_GE(period.started, period.submitted);
    EXPECT_GE(period.ended, period.started);
}

TEST(Medium_QueueProfiling, SY_IN_MODE(KeepsTheTimesInTheEventAfterTheQueue))
{
    event filled;
    int number = 0;
    {
        queue made{enable_profiling{}};
        filled = made.fill(&number, 1, 1);
    }
    const event copy = filled;
    filled = event();
    EXPECT_GE(Period(copy).ended, Period(copy).started);
}

TEST(Medium_QueueProfiling, SY_IN_MODE(IsRefusedForAnEventOfAQueueWithoutIt))
{
    queue made;
    int number = 0;
    EXPECT_FALSE(made.has_property<enable_profiling>());
    EXPECT_TRUE(queue{enable_profiling{}}.has_property<enable_profiling>());
    expect_no_times(made.fill(&number, 1, 1));
    expect_no_times(event());
    made.wait();
}
