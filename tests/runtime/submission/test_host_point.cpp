/**************************************************************************/
/* test_host_point.cpp                                                    */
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
 * @file test_host_point.cpp
 * @brief Tests a point that its owner reaches.
 * @author Mustafa Garip
 * @see tests/runtime/submission/README.md
 */

#include <SushiSYCL/submission/host_point.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include <SushiSYCL/submission/issue_waiter.hpp>

#include "open_points.hpp"
#include "recorded_queue.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Writes its number to a list when it goes on.
    class ListedWaiter final : public IssueWaiter
    {
        public:
            /// @brief Writes @p number to @p list.
            ListedWaiter(std::vector<int>& list, int number) noexcept : list_(list), number_(number)
            {
            }

            void resume() noexcept override
            {
                list_.push_back(number_);
            }

        private:
            std::vector<int>& list_;
            int number_;
    };
} // namespace

TEST(Small_HostPoint, IsReachedWhenItsOwnerSaysSo)
{
    HostPoint point = open_point();
    const Mark mark = point.mark();
    EXPECT_FALSE(mark.is_issued());
    EXPECT_FALSE(mark.is_reached().value());
    point.reach(Status::Ok);
    EXPECT_TRUE(mark.is_issued());
    EXPECT_TRUE(mark.is_reached().value());
    EXPECT_EQ(mark.wait(), Status::Ok);
}

TEST(Small_HostPoint, IsReachedAtTheEndOfItsOwnerAtTheLatest)
{
    std::optional<HostPoint> point = open_point();
    const Mark mark = point->mark();
    const std::optional<HostPoint> moved = std::move(point);
    point.reset();
    EXPECT_FALSE(mark.is_issued());
    std::optional<HostPoint> last = open_point();
    const Mark other = last->mark();
    last.reset();
    EXPECT_EQ(other.wait(), Status::Ok);
}

TEST(Small_HostPoint, HandsItsFailureToWhoeverWaitsForIt)
{
    HostPoint point = open_point();
    const Mark mark = point.mark();
    EXPECT_EQ(mark.status(), Status::Ok);
    point.reach(Status::HostTaskFailed);
    EXPECT_EQ(mark.status(), Status::HostTaskFailed);
    EXPECT_EQ(mark.wait(), Status::HostTaskFailed);
}

TEST(Small_HostPoint, HasNoTime)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    HostPoint point = open_point();
    point.reach(Status::Ok);
    const Mark of_stream = queue->mark().value();
    EXPECT_EQ(of_stream.elapsed_since(point.mark()).status(), Status::Unsupported);
    EXPECT_EQ(point.mark().elapsed_since(of_stream).status(), Status::Unsupported);
    EXPECT_EQ(point.mark().reached_at().status(), Status::Unsupported);
}

TEST(Small_HostPoint, LetsItsWaitersGoOnInTheOrderTheyCame)
{
    std::vector<int> list;
    HostPoint point = open_point();
    for (int number = 1; number <= 3; ++number)
    {
        ASSERT_TRUE(point.mark().wake_when_issued(std::make_shared<ListedWaiter>(list, number)));
    }
    EXPECT_TRUE(list.empty());
    point.reach(Status::Ok);
    EXPECT_EQ(list, (std::vector<int>{1, 2, 3}));
    EXPECT_FALSE(point.mark().wake_when_issued(std::make_shared<ListedWaiter>(list, 4)));
    EXPECT_EQ(list.size(), 3U);
}
