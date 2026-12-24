/**************************************************************************/
/* test_retired_objects.cpp                                               */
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
 * @file test_retired_objects.cpp
 * @brief Tests when an object nobody holds is destroyed.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/retired_objects.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <optional>
#include <utility>

#include "recorded_shared_queue.hpp"

using namespace SushiSYCL::Api;

namespace
{
    /// @brief Is as far with the device as the test says and counts its ends.
    class ToldObject final : public Drainable
    {
        public:
            /// @brief Reads @p state and adds to @p ends, which both outlive the object.
            ToldObject(const DrainState& state, int& ends) noexcept : state_(state), ends_(ends)
            {
            }

            ToldObject(const ToldObject&) = delete;
            ToldObject& operator=(const ToldObject&) = delete;
            ToldObject(ToldObject&&) = delete;
            ToldObject& operator=(ToldObject&&) = delete;

            ~ToldObject() override
            {
                ++ends_;
            }

            [[nodiscard]] DrainState drain_state() override
            {
                return state_;
            }

        private:
            const DrainState& state_;
            int& ends_;
    };

    /// @brief Lets go of another object when it ends, as a graph does of its queue.
    class ObjectWithAnother final : public Drainable
    {
        public:
            /// @brief Retires @p other in @p retired at the end.
            ObjectWithAnother(RetiredObjects& retired, std::unique_ptr<Drainable> other) noexcept
                : retired_(retired), other_(std::move(other))
            {
            }

            ObjectWithAnother(const ObjectWithAnother&) = delete;
            ObjectWithAnother& operator=(const ObjectWithAnother&) = delete;
            ObjectWithAnother(ObjectWithAnother&&) = delete;
            ObjectWithAnother& operator=(ObjectWithAnother&&) = delete;

            ~ObjectWithAnother() override
            {
                retired_.retire(std::move(other_));
            }

            [[nodiscard]] DrainState drain_state() override
            {
                return DrainState::Running;
            }

        private:
            RetiredObjects& retired_;
            std::unique_ptr<Drainable> other_;
    };

    /// @brief Retires objects the device is as far with as the test says.
    class Small_RetiredObjects : public testing::Test
    {
        protected:
            /// @brief Retires an object whose state is @p state now and whenever it is asked.
            void retire(const DrainState& state)
            {
                retired_->retire(std::make_unique<ToldObject>(state, ends_));
            }

            int ends_ = 0;
            std::optional<RetiredObjects> retired_{std::in_place};
    };
} // namespace

TEST_F(Small_RetiredObjects, EndAnObjectAtOnceThatIsDrained)
{
    const DrainState state = DrainState::Drained;
    retire(state);
    EXPECT_EQ(ends_, 1);
}

TEST_F(Small_RetiredObjects, KeepAnObjectUntilItIsDrained)
{
    DrainState state = DrainState::Running;
    retire(state);
    retired_->collect();
    EXPECT_EQ(ends_, 0);

    state = DrainState::Drained;
    retired_->collect();
    EXPECT_EQ(ends_, 1);
}

TEST_F(Small_RetiredObjects, EndADrainedObjectWhenAnotherOneRetires)
{
    DrainState state = DrainState::Running;
    const DrainState other = DrainState::Running;
    retire(state);
    state = DrainState::Drained;
    retire(other);
    EXPECT_EQ(ends_, 1);
}

TEST_F(Small_RetiredObjects, CollectAllButTheOnesTheHostHolds)
{
    const DrainState running = DrainState::Running;
    const DrainState held = DrainState::Held;
    retire(running);
    retire(held);
    retire(running);
    EXPECT_TRUE(retired_->collect_all());
    EXPECT_EQ(ends_, 2);
    EXPECT_FALSE(retired_->collect_all());
}

TEST_F(Small_RetiredObjects, EndWhatIsLeftWithThemselves)
{
    const DrainState state = DrainState::Held;
    retire(state);
    retired_.reset();
    EXPECT_EQ(ends_, 1);
}

TEST_F(Small_RetiredObjects, EndWithThemselvesWhatAnEndRetires)
{
    const DrainState state = DrainState::Running;
    retired_->retire(std::make_unique<ObjectWithAnother>(
        *retired_, std::make_unique<ToldObject>(state, ends_)));
    EXPECT_EQ(ends_, 0);
    retired_.reset();
    EXPECT_EQ(ends_, 1);
}

TEST(Small_RetiredQueue, EndsAfterItsCommandsAndBlocksNobody)
{
    RecordedSharedQueue queue(QueueOrder::InOrder);
    static_cast<void>(queue.copy_behind());
    queue.let_go();
    queue.retired().collect();
    EXPECT_EQ(queue.ends(), 0);
    EXPECT_EQ(queue.recording().waits, 0);

    queue.recording().is_reached = true;
    queue.retired().collect();
    EXPECT_EQ(queue.ends(), 1);
}

TEST(Small_RetiredQueue, EndsAtOnceWithoutCommands)
{
    RecordedSharedQueue queue(QueueOrder::OutOfOrder);
    queue.let_go();
    EXPECT_EQ(queue.ends(), 1);
}
