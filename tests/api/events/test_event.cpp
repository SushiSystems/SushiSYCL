/**************************************************************************/
/* test_event.cpp                                                         */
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
 * @file test_event.cpp
 * @brief Tests what an event says about its command.
 * @author Mustafa Garip
 * @see tests/api/events/README.md
 */

#include <SushiSYCL/events/event.hpp>

#include <gtest/gtest.h>

#include <array>
#include <functional>
#include <vector>

#include <SushiSYCL/queues/queue.hpp>

using sycl::event;
using status = sycl::info::event::command_execution_status;

TEST(Medium_Event, WithoutACommandHasEnded)
{
    event nothing;
    EXPECT_EQ(nothing.get_info<status>(), sycl::info::event_command_status::complete);
    EXPECT_NO_THROW(nothing.wait_and_throw());
    EXPECT_EQ(nothing.get_backend(), sycl::device().get_backend());
}

TEST(Small_Event, WithoutACommandEqualsItsCopiesAlone)
{
    const event first;
    const event copy = first;
    const event second;
    EXPECT_EQ(first, copy);
    EXPECT_EQ(std::hash<event>()(first), std::hash<event>()(copy));
    EXPECT_NE(first, second);
}

TEST(Medium_Event, EndsWithItsCommand)
{
    sycl::queue queue;
    const std::array<int, 4> source{1, 2, 3, 4};
    std::array<int, 4> destination{};
    event copied = queue.memcpy(destination.data(), source.data(), sizeof(source));
    copied.wait();
    EXPECT_EQ(destination, source);
    EXPECT_EQ(copied.get_info<status>(), sycl::info::event_command_status::complete);
    EXPECT_EQ(copied.get_backend(), queue.get_backend());
}

TEST(Medium_Event, OutlivesItsQueue)
{
    std::array<int, 4> numbers{};
    event filled;
    {
        sycl::queue queue;
        filled = queue.fill(numbers.data(), 5, numbers.size());
    }
    filled.wait();
    EXPECT_EQ(numbers, (std::array<int, 4>{5, 5, 5, 5}));
}

TEST(Medium_Event, EqualsTheEventsOfTheSameCommand)
{
    sycl::queue queue;
    std::array<int, 1> number{};
    const event first = queue.fill(number.data(), 1, 1);
    const event copy = first;
    const event second = queue.fill(number.data(), 2, 1, first);
    EXPECT_EQ(first, copy);
    EXPECT_EQ(std::hash<event>()(first), std::hash<event>()(copy));
    EXPECT_NE(first, second);
    event::wait({first, second});
    EXPECT_EQ(number[0], 2);
}
