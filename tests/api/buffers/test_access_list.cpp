/**************************************************************************/
/* test_access_list.cpp                                                   */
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
 * @file test_access_list.cpp
 * @brief Tests the list of the buffers a command uses.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#include <SushiSYCL/buffers/access_list.hpp>

#include <gtest/gtest.h>

#include <cstring>
#include <memory>

#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/events/queue_share.hpp>
#include <SushiSYCL/queues/queue_access.hpp>

#include "plain_request.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

namespace
{
    /// @brief Returns a queue of @p device for commands nobody gives.
    QueueShare queue_of(const sycl::device& device)
    {
        SharedQueue* queue = nullptr;
        const Status created = create_queue(DeviceAccess::handle_of(device), {true, false},
                                            {nullptr,
                                             [](void* /*data*/)
                                             {
                                             },
                                             nullptr},
                                            queue);
        return created == Status::Ok ? QueueShare(queue) : QueueShare();
    }
} // namespace

/// @brief Has a list for a queue of the default device, and a part of 8 bytes of a buffer of 16.
class Medium_AccessList : public testing::Test
{
    protected:
        int numbers[4] = {};
        int ends = 0;
        sycl::device device;
        QueueShare queue = queue_of(device);
        BufferPart whole{plain_request(numbers, sizeof(numbers), ends), {}};
        BufferPart part{whole, 4, 8};
        AccessList list{*queue.get(), device};
};

TEST_F(Medium_AccessList, FindsThePlaceOfAPart)
{
    EXPECT_EQ(list.add(part, {false, true, true}), numbers + 1);
    ASSERT_EQ(list.accesses().size(), 1U);
    EXPECT_EQ(list.accesses()[0].begin, 4U);
    EXPECT_EQ(list.accesses()[0].size, 8U);
    EXPECT_TRUE(list.accesses()[0].writes);
}

TEST_F(Medium_AccessList, PutsAddressesInThePlaceOfStandIns)
{
    const StandIn& stand_in = part.stand_in(false);
    list.add(stand_in, {});
    const void* words[5] = {&stand_in, nullptr, &stand_in, &stand_in, numbers};
    list.replace_stand_ins(words, sizeof(words));
    EXPECT_EQ(words[0], &stand_in);
    EXPECT_EQ(words[2], numbers + 1);
    EXPECT_EQ(words[3], &stand_in);
    EXPECT_EQ(words[4], numbers);
}

TEST_F(Medium_AccessList, FindsStandInsBesideOddSizes)
{
    const StandIn& stand_in = part.stand_in(false);
    list.add(stand_in, {});
    struct
    {
            char letter;
            const void* words[2];
            char last;
    } object{'a', {&stand_in, &stand_in}, 'b'};
    list.replace_stand_ins(&object, sizeof(object));
    EXPECT_EQ(object.words[0], numbers + 1);
    EXPECT_EQ(object.last, 'b');
}

TEST_F(Medium_AccessList, RefusesAStandInNobodyAdded)
{
    list.add(part.stand_in(false), {});
    EXPECT_EQ(list.address_of(part.stand_in(false)), numbers + 1);
    try
    {
        static_cast<void>(list.address_of(part.stand_in(true)));
        FAIL() << "a stand-in nobody added has an address";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::kernel_argument);
    }
}

TEST_F(Medium_AccessList, TurnsAnAccessIntoAReadOnTheHost)
{
    void* const address = list.add(whole, {false, false, true});
    list.move_to_host(address);
    const BufferAccess& access = list.accesses()[0];
    EXPECT_TRUE(access.is_on_host && access.needs_data);
    EXPECT_FALSE(access.writes);
}

TEST_F(Medium_AccessList, KeepsTheBuffers)
{
    int own_ends = 0;
    {
        AccessList own(*queue.get(), device);
        {
            const BufferPart gone(plain_request(numbers, sizeof(numbers), own_ends), {});
            own.add(gone, {});
        }
        EXPECT_EQ(own_ends, 0);
    }
    EXPECT_EQ(own_ends, 1);
}
