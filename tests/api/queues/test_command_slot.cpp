/**************************************************************************/
/* test_command_slot.cpp                                                  */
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
 * @file test_command_slot.cpp
 * @brief Tests how a command group keeps its command.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/command_slot.hpp>

#include <gtest/gtest.h>

#include <array>
#include <memory>
#include <utility>

#include <SushiSYCL/events/queue_share.hpp>
#include <SushiSYCL/exceptions/exception.hpp>

using SushiSYCL::Api::CommandSlot;
using SushiSYCL::Api::QueueCommands;
using SushiSYCL::Api::QueueShare;

TEST(Small_CommandSlot, GivesTheCommandItKeeps)
{
    const QueueShare no_queue;
    QueueCommands commands(no_queue, {});
    CommandSlot slot;
    int given = 0;
    slot.give_to(commands);
    slot.keep(
        [&given](QueueCommands&)
        {
            ++given;
        });
    EXPECT_EQ(given, 0);
    slot.give_to(commands);
    EXPECT_EQ(given, 1);
}

TEST(Small_CommandSlot, DestroysACommandOfAnySize)
{
    const auto witness = std::make_shared<int>(0);
    {
        CommandSlot small;
        small.keep(
            [witness](QueueCommands&)
            {
            });
        CommandSlot large;
        large.keep(
            [witness, ballast = std::array<char, 4096>{}](QueueCommands&)
            {
                static_cast<void>(ballast);
            });
        EXPECT_EQ(witness.use_count(), 3);
    }
    EXPECT_EQ(witness.use_count(), 1);
}

TEST(Small_CommandSlot, GivesACommandThatCanOnlyBeMoved)
{
    const QueueShare no_queue;
    QueueCommands commands(no_queue, {});
    CommandSlot slot;
    std::unique_ptr<int> taken;
    slot.keep(
        [&taken, number = std::make_unique<int>(3)](QueueCommands&) mutable
        {
            taken = std::move(number);
        });
    slot.give_to(commands);
    EXPECT_EQ(*taken, 3);
}

TEST(Small_CommandSlot, RefusesASecondCommand)
{
    CommandSlot slot;
    slot.keep(
        [](QueueCommands&)
        {
        });
    try
    {
        slot.keep(
            [](QueueCommands&)
            {
            });
        FAIL() << "a second command was kept";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::invalid);
    }
}
