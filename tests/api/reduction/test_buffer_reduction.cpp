/**************************************************************************/
/* test_buffer_reduction.cpp                                              */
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
 * @file test_buffer_reduction.cpp
 * @brief Tests which buffers a reduction takes.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/buffer_reduction.hpp>

#include <gtest/gtest.h>

#include <vector>

#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/queues/handler.hpp>
#include <SushiSYCL/queues/queue.hpp>

using sycl::property::reduction::initialize_to_identity;

TEST(Medium_BufferReduction, NeedsTheOldValueUnlessItStartsOver)
{
    int number = 0;
    sycl::queue queue;
    sycl::buffer<int> buffer(&number, 1);
    queue.submit(
        [&](sycl::handler& group)
        {
            SushiSYCL::Api::AccessList& list = group;
            static_cast<void>(sycl::reduction(buffer, group, sycl::plus<>()));
            static_cast<void>(
                sycl::reduction(buffer, group, 0, sycl::plus<>(), initialize_to_identity()));
            ASSERT_EQ(list.accesses().size(), 2U);
            EXPECT_TRUE(list.accesses()[0].needs_data && list.accesses()[0].writes);
            EXPECT_TRUE(!list.accesses()[1].needs_data && list.accesses()[1].writes);
        });
}
