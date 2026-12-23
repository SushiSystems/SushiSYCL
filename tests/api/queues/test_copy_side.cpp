/**************************************************************************/
/* test_copy_side.cpp                                                     */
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
 * @file test_copy_side.cpp
 * @brief Tests what a copy knows of its two sides.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/copy_side.hpp>

#include <gtest/gtest.h>

#include <memory>

using SushiSYCL::Api::CopySide;

static_assert(CopySide<int*>::K_CAN_WRITE && !CopySide<const int*>::K_CAN_WRITE);
static_assert(!CopySide<std::shared_ptr<const int>>::K_CAN_WRITE);
static_assert(CopySide<sycl::accessor<int>>::K_CAN_READ);
static_assert(!CopySide<sycl::accessor<const int>>::K_CAN_WRITE);
static_assert(!CopySide<sycl::accessor<int, 1, sycl::access_mode::write>>::K_CAN_READ);

TEST(Small_CopySide, HasTheRowsOfAnAccessor)
{
    sycl::buffer<int, 2> buffer(sycl::range<2>(3, 4));
    const sycl::accessor block(buffer, sycl::range<2>(2, 3));
    const auto rows = CopySide<sycl::accessor<int, 2>>::rows(block, 0);
    EXPECT_EQ(rows.row_size, 12U);
    EXPECT_EQ(rows.row_count, 2U);
    EXPECT_EQ(rows.row_stride, 16U);
}

TEST(Small_CopySide, HasOneRowBehindAPointer)
{
    int number = 0;
    EXPECT_EQ(CopySide<int*>::rows(&number, 4).row_size, 4U);
    EXPECT_EQ(CopySide<std::shared_ptr<int>>::rows(nullptr, 8).row_size, 8U);
}
