/**************************************************************************/
/* test_failure_handler.cpp                                               */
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
 * @file test_failure_handler.cpp
 * @brief Tests who gets the failures of a queue.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/failure_handler.hpp>

#include <gtest/gtest.h>

#include <exception>
#include <system_error>
#include <vector>

using SushiSYCL::Status;
using SushiSYCL::Api::FailureHandler;
using SushiSYCL::Api::QueueCallbacks;

namespace
{
    /// @brief Hands @p failures to a handler as the library does.
    void report(FailureHandler* handler, const std::vector<Status>& failures)
    {
        const QueueCallbacks callbacks = FailureHandler::callbacks_of(handler);
        callbacks.report(callbacks.data, failures.data(), failures.size());
        callbacks.destroy(callbacks.data);
    }

    /// @brief Returns a handler that adds the code of each exception to @p codes.
    sycl::async_handler collect_in(std::vector<std::error_code>& codes)
    {
        return [&codes](sycl::exception_list failures)
        {
            for (const std::exception_ptr& failure : failures)
            {
                try
                {
                    std::rethrow_exception(failure);
                }
                catch (const sycl::exception& error)
                {
                    EXPECT_TRUE(error.has_context());
                    codes.push_back(error.code());
                }
            }
        };
    }
} // namespace

TEST(Medium_FailureHandler, GetsAnExceptionPerFailure)
{
    std::vector<std::error_code> codes;
    report(new FailureHandler(sycl::context(), collect_in(codes)),
           {Status::OutOfDeviceMemory, Status::BackendFailure});
    EXPECT_EQ(codes,
              (std::vector<std::error_code>{sycl::errc::memory_allocation, sycl::errc::runtime}));
}

TEST(Medium_FailureHandler, IsThatOfTheContextWithoutOneOfItsOwn)
{
    std::vector<std::error_code> own;
    std::vector<std::error_code> shared;
    const sycl::context context(collect_in(shared));
    report(new FailureHandler(context, collect_in(own)), {Status::BackendFailure});
    EXPECT_EQ(own.size(), 1U);
    EXPECT_TRUE(shared.empty());
    report(new FailureHandler(context, {}), {Status::BackendFailure});
    EXPECT_EQ(shared.size(), 1U);
}

TEST(Medium_FailureHandlerDeathTest, EndsTheProgramWhenThereIsNone)
{
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    EXPECT_DEATH(report(new FailureHandler(sycl::context(), {}), {Status::BackendFailure}),
                 "BackendFailure");
}
