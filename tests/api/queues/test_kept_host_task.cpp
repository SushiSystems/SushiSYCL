/**************************************************************************/
/* test_kept_host_task.cpp                                                */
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
 * @file test_kept_host_task.cpp
 * @brief Tests the callable of a host task as the library uses it.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/kept_host_task.hpp>

#include <gtest/gtest.h>

#include <exception>
#include <memory>
#include <stdexcept>
#include <utility>

using SushiSYCL::Api::HostTaskRequest;
using SushiSYCL::Api::KeptHostTask;
using SushiSYCL::Api::QueueCallbacks;

namespace
{
    /// @brief Returns the request for @p task, whose exception goes to @p thrown.
    template <typename Task>
    HostTaskRequest request_of(Task task, std::exception_ptr& thrown)
    {
        const QueueCallbacks callbacks{&thrown, nullptr, nullptr,
                                       [](void* data, const std::exception_ptr& exception)
                                       {
                                           *static_cast<std::exception_ptr*>(data) = exception;
                                       }};
        return KeptHostTask<Task>::request_of(std::move(task), callbacks);
    }
} // namespace

TEST(Small_KeptHostTask, CallsATaskThatCanOnlyBeMoved)
{
    std::exception_ptr thrown;
    int seen = 0;
    const HostTaskRequest request = request_of(
        [&seen, number = std::make_unique<int>(5)]() mutable
        {
            seen = *std::exchange(number, nullptr);
        },
        thrown);
    request.run(request.data);
    EXPECT_EQ(seen, 5);
    EXPECT_FALSE(thrown);
    request.destroy(request.data);
}

TEST(Small_KeptHostTask, KeepsWhatItsTaskThrows)
{
    std::exception_ptr thrown;
    const HostTaskRequest request = request_of(
        []
        {
            throw std::out_of_range("no such row");
        },
        thrown);
    request.run(request.data);
    EXPECT_THROW(std::rethrow_exception(thrown), std::out_of_range);
    request.destroy(request.data);
}

TEST(Small_KeptHostTask, DestroysItsTaskWithoutACall)
{
    std::exception_ptr thrown;
    const auto witness = std::make_shared<int>(0);
    const HostTaskRequest request = request_of(
        [witness]
        {
            ++*witness;
        },
        thrown);
    EXPECT_EQ(witness.use_count(), 2);
    request.destroy(request.data);
    EXPECT_EQ(witness.use_count(), 1);
    EXPECT_EQ(*witness, 0);
}
