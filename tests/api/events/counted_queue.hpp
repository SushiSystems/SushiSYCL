/**************************************************************************/
/* counted_queue.hpp                                                      */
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
 * @file counted_queue.hpp
 * @brief Declares a queue of the library that counts what reaches the program.
 * @author Mustafa Garip
 * @see tests/api/events/README.md
 */

#pragma once

#include <gtest/gtest.h>

#include <cstddef>

#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/event_tickets/queue_callbacks.hpp>
#include <SushiSYCL/events/queue_share.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/queues/queue_access.hpp>

/// @brief Returns the first share of an in-order queue that adds one to @p ends when it ends, and
/// notes when its commands ran if @p is_timed.
/// @pre The test waits for every command it gives, since a later end would write to @p ends.
inline SushiSYCL::Api::QueueShare queue_counting(int& ends, bool is_timed = false)
{
    using namespace SushiSYCL::Api;
    DeviceHandle device = nullptr;
    require(find_default_device(device), "the choice of a device");
    const QueueCallbacks callbacks{&ends,
                                   [](void* data)
                                   {
                                       ++*static_cast<int*>(data);
                                   },
                                   [](void*, const SushiSYCL::Status*, std::size_t count)
                                   {
                                       EXPECT_EQ(count, 0U);
                                   },
                                   nullptr};
    SharedQueue* queue = nullptr;
    require(create_queue(device, {true, is_timed}, callbacks, queue), "a new queue");
    return QueueShare(queue);
}
