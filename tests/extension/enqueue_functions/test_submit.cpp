/**************************************************************************/
/* test_submit.cpp                                                        */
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
 * @file test_submit.cpp
 * @brief Tests command groups given with and without an event.
 * @author Mustafa Garip
 * @see tests/extension/enqueue_functions/README.md
 */

#include <SushiSYCL/enqueue_functions/submit.hpp>

#include <gtest/gtest.h>

#include <type_traits>

namespace experimental = sycl::ext::oneapi::experimental;

TEST(Medium_Submit, RunsTheCommandOfTheGroup)
{
    sycl::queue queue{sycl::property::queue::in_order{}};
    int number = 0;
    const auto add_one = [&number](sycl::handler& group)
    {
        group.host_task(
            [&number]
            {
                ++number;
            });
    };
    static_assert(std::is_void_v<decltype(experimental::submit(queue, add_one))>);
    experimental::submit(queue, add_one);
    experimental::submit(queue, experimental::properties{}, add_one);
    experimental::submit_with_event(queue, experimental::properties{}, add_one).wait();
    EXPECT_EQ(number, 3);
    experimental::submit_with_event(queue, add_one).wait();
    EXPECT_EQ(number, 4);
}
