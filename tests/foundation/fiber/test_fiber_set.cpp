/**************************************************************************/
/* test_fiber_set.cpp                                                     */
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
 * @file test_fiber_set.cpp
 * @brief Tests that a thread switches between stacks and that each keeps what is on it.
 * @author Mustafa Garip
 * @see tests/foundation/fiber/README.md
 */

#include <SushiSYCL/fiber/fiber_set.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cfenv>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <numeric>
#include <thread>
#include <utility>
#include <vector>

using SushiSYCL::FiberSet;

namespace
{
    /// @brief Counts the bytes of a stack of the tests.
    constexpr std::size_t K_STACK_BYTES = 256 * 1024;

    /// @brief Runs one function on every fiber of a set, then goes to the thread.
    class FiberProgram final
    {
        public:
            /// @brief Runs @p run, which receives the set, on every fiber.
            explicit FiberProgram(std::function<void(FiberSet&)> run)
                : run_(std::move(run)), fibers_(K_STACK_BYTES, &FiberProgram::body, this)
            {
            }

            /// @brief Returns the fibers, none at first.
            [[nodiscard]] FiberSet& fibers() noexcept
            {
                return fibers_;
            }

        private:
            /// @brief Runs the function of the program @p context, then leaves for good.
            static void body(void* context) noexcept
            {
                auto* const program = static_cast<FiberProgram*>(context);
                program->run_(program->fibers_);
                program->fibers_.switch_to(FiberSet::K_THREAD);
            }

            std::function<void(FiberSet&)> run_;
            FiberSet fibers_;
    };

    /// @brief Fills @p depth frames of the stack with numbers and returns their sum.
    std::uint64_t sum_of_frames(std::uint64_t depth)
    {
        std::array<std::uint64_t, 32> frame;
        std::iota(frame.begin(), frame.end(), depth);
        const std::uint64_t below = depth == 0 ? 0 : sum_of_frames(depth - 1);
        return std::accumulate(frame.begin(), frame.end(), below);
    }
} // namespace

TEST(Small_FiberSet, NumbersItsFibersFromOneOn)
{
    FiberProgram program(
        [](FiberSet&)
        {
        });
    EXPECT_EQ(program.fibers().add(), 1U);
    EXPECT_EQ(program.fibers().add(), 2U);
}

TEST(Small_FiberSet, StartsAFiberWhenItIsFirstSwitchedTo)
{
    int runs = 0;
    FiberProgram program(
        [&runs](FiberSet&)
        {
            ++runs;
        });
    program.fibers().enter();
    const std::uint32_t fiber = program.fibers().add();
    EXPECT_EQ(runs, 0);
    program.fibers().switch_to(fiber);
    EXPECT_EQ(runs, 1);
}

TEST(Small_FiberSet, GoesOnWhereAPlaceWasSuspended)
{
    std::vector<int> steps;
    FiberProgram program(
        [&steps](FiberSet& fibers)
        {
            steps.push_back(1);
            fibers.switch_to(FiberSet::K_THREAD);
            steps.push_back(3);
        });
    program.fibers().enter();
    const std::uint32_t fiber = program.fibers().add();
    program.fibers().switch_to(fiber);
    steps.push_back(2);
    program.fibers().switch_to(fiber);
    steps.push_back(4);
    EXPECT_EQ(steps, (std::vector<int>{1, 2, 3, 4}));
}

TEST(Small_FiberSet, KeepsTheLocalsOfEveryStackApart)
{
    constexpr std::uint32_t K_FIBERS = 260;
    std::uint32_t started = 0;
    std::uint32_t kept = 0;
    FiberProgram program(
        [&](FiberSet& fibers)
        {
            const std::uint32_t number = ++started;
            std::array<std::uint32_t, 64> numbers;
            numbers.fill(number);
            fibers.switch_to(number == K_FIBERS ? 1 : number + 1);
            const std::uint32_t sum = std::accumulate(numbers.begin(), numbers.end(), 0U);
            kept += sum == number * numbers.size() ? 1 : 0;
            if (number != K_FIBERS)
            {
                fibers.switch_to(number + 1);
            }
        });
    program.fibers().enter();
    for (std::uint32_t fiber = 0; fiber < K_FIBERS; ++fiber)
    {
        static_cast<void>(program.fibers().add());
    }
    program.fibers().switch_to(1);
    EXPECT_EQ(started, K_FIBERS);
    EXPECT_EQ(kept, K_FIBERS);
}

TEST(Small_FiberSet, GivesAFiberMostOfItsStackSize)
{
    constexpr std::uint64_t K_DEPTH = 256;
    std::uint64_t sum = 0;
    FiberProgram program(
        [&sum](FiberSet&)
        {
            sum = sum_of_frames(K_DEPTH);
        });
    program.fibers().enter();
    program.fibers().switch_to(program.fibers().add());
    EXPECT_EQ(sum, sum_of_frames(K_DEPTH));
}

TEST(Small_FiberSet, KeepsTheRoundingModeOfEveryPlace)
{
    int mode_on_return = 0;
    FiberProgram program(
        [&mode_on_return](FiberSet& fibers)
        {
            std::fesetround(FE_UPWARD);
            fibers.switch_to(FiberSet::K_THREAD);
            mode_on_return = std::fegetround();
        });
    program.fibers().enter();
    const std::uint32_t fiber = program.fibers().add();
    program.fibers().switch_to(fiber);
    EXPECT_EQ(std::fegetround(), FE_TONEAREST);
    program.fibers().switch_to(fiber);
    EXPECT_EQ(mode_on_return, FE_UPWARD);
    EXPECT_EQ(std::fegetround(), FE_TONEAREST);
}

TEST(Medium_FiberSet, EndsItsFibersAfterItsThread)
{
    int steps = 0;
    {
        FiberProgram program(
            [&steps](FiberSet& fibers)
            {
                ++steps;
                fibers.switch_to(FiberSet::K_THREAD);
                ++steps;
            });
        std::thread runner(
            [&program]
            {
                program.fibers().enter();
                program.fibers().switch_to(program.fibers().add());
            });
        runner.join();
    }
    EXPECT_EQ(steps, 1);
}
