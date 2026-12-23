/**************************************************************************/
/* test_buffer_part.cpp                                                   */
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
 * @file test_buffer_part.cpp
 * @brief Tests what the parts of a buffer share.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#include <SushiSYCL/buffers/buffer_part.hpp>

#include <gtest/gtest.h>

#include <optional>
#include <utility>

#include "plain_request.hpp"

using namespace SushiSYCL::Api;

TEST(Small_BufferPart, KeepsTheWholeBuffer)
{
    int numbers[4] = {};
    int ends = 0;
    std::optional<BufferPart> whole(std::in_place, plain_request(numbers, sizeof(numbers), ends),
                                    sycl::property_list());
    std::optional<BufferPart> part(std::in_place, *whole, 4, 8);
    EXPECT_EQ(&part->buffer(), &whole->buffer());
    EXPECT_EQ(part->begin(), 4U);
    EXPECT_EQ(part->size(), 8U);
    EXPECT_TRUE(part->is_sub_buffer() && !whole->is_sub_buffer());
    whole.reset();
    EXPECT_EQ(ends, 0);
    part.reset();
    EXPECT_EQ(ends, 1);
}

TEST(Small_BufferPart, HasAStandInForEachKindOfPlaceholder)
{
    int number = 0;
    int ends = 0;
    const BufferPart part(plain_request(&number, sizeof(number), ends), {});
    EXPECT_TRUE(part.stand_in(true).discards);
    EXPECT_FALSE(part.stand_in(false).discards);
    EXPECT_EQ(part.stand_in(true).part, &part);
    EXPECT_EQ(&part.stand_in(false), &part.stand_in(false));
}

TEST(Medium_BufferPart, AllowsTheDevicesOfItsContextAlone)
{
    int number = 0;
    int ends = 0;
    const sycl::device device;
    const sycl::property_list bound{sycl::property::buffer::context_bound(sycl::context(device))};
    const BufferPart part(plain_request(&number, sizeof(number), ends), bound);
    EXPECT_TRUE(part.allows(device));
    EXPECT_TRUE(BufferPart(plain_request(&number, sizeof(number), ends), {}).allows(device));
}
