/**************************************************************************/
/* test_order.cpp                                                         */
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
 * @file test_order.cpp
 * @brief Tests that a stream keeps its order whatever the other streams do.
 * @author Mustafa Garip
 * @see tests/backend/host/README.md
 */

#include <SushiSYCL/host/host_backend.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <thread>
#include <vector>

#include "host_launch.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Counts the commands each stream gets in the tests below.
    constexpr int K_COMMANDS = 2000;

    /// @brief Is a kernel that writes its number behind those of the kernels before it.
    struct Append
    {
            std::vector<int>* numbers;
            int number;

            void operator()(std::uint64_t, std::uint64_t, std::uint64_t) const
            {
                numbers->push_back(number);
            }
    };

    /// @brief Launches K_COMMANDS kernels on @p stream that append 0, 1, 2 and so on to @p numbers.
    /// @return Whether every launch succeeded.
    bool append_numbers(Stream& stream, std::vector<int>& numbers)
    {
        bool is_ok = true;
        for (int number = 0; number < K_COMMANDS; ++number)
        {
            is_ok &= stream.launch(launch_of(Append{&numbers, number}, {1, 1, 1})) == Status::Ok;
        }
        return is_ok;
    }

    /// @brief Returns whether @p numbers holds 0, 1, 2 and so on to K_COMMANDS.
    bool is_in_order(const std::vector<int>& numbers)
    {
        return numbers.size() == static_cast<std::size_t>(K_COMMANDS) &&
               std::ranges::is_sorted(numbers) &&
               std::ranges::adjacent_find(numbers) == numbers.end();
    }
} // namespace

TEST(Medium_HostOrder, HoldsForStreamsFilledByThreadsAtOnce)
{
    const std::unique_ptr<Context> context = open_host(2);
    std::vector<std::vector<int>> numbers(4);
    {
        std::vector<std::jthread> threads;
        for (std::vector<int>& own : numbers)
        {
            threads.emplace_back(
                [&context, &own]
                {
                    const std::unique_ptr<Stream> stream = context->create_stream().value();
                    EXPECT_TRUE(append_numbers(*stream, own));
                    EXPECT_EQ(stream->synchronise(), Status::Ok);
                });
        }
    }
    EXPECT_TRUE(std::ranges::all_of(numbers, is_in_order));
}

TEST(Medium_HostOrder, PassesFromStreamToStreamThroughMarkers)
{
    const std::unique_ptr<Context> context = open_host(3);
    const std::unique_ptr<Stream> first = context->create_stream().value();
    const std::unique_ptr<Stream> second = context->create_stream().value();
    std::vector<std::unique_ptr<Marker>> markers;
    std::vector<int> numbers;
    for (int number = 0; number < K_COMMANDS; ++number)
    {
        // Each kernel runs on the other stream than the one before it and waits for that one.
        Stream& stream = number % 2 == 0 ? *first : *second;
        if (!markers.empty())
        {
            ASSERT_EQ(stream.wait_for(*markers.back()), Status::Ok);
        }
        ASSERT_EQ(stream.launch(launch_of(Append{&numbers, number}, {1, 1, 1})), Status::Ok);
        markers.push_back(context->create_marker(MarkerTiming::Untimed).value());
        ASSERT_EQ(stream.record(*markers.back()), Status::Ok);
    }
    ASSERT_EQ(first->synchronise(), Status::Ok);
    ASSERT_EQ(second->synchronise(), Status::Ok);
    EXPECT_TRUE(is_in_order(numbers));
}

TEST(Medium_HostOrder, EndsEveryCommandBeforeItsStreamIsGone)
{
    const std::unique_ptr<Context> context = open_host(2);
    std::vector<int> numbers;
    {
        const std::unique_ptr<Stream> stream = context->create_stream().value();
        ASSERT_TRUE(append_numbers(*stream, numbers));
    }
    EXPECT_TRUE(is_in_order(numbers));
}
