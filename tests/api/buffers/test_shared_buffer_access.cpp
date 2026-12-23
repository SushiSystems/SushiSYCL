/**************************************************************************/
/* test_shared_buffer_access.cpp                                          */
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
 * @file test_shared_buffer_access.cpp
 * @brief Tests what the library says to the headers of buffers.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#include <SushiSYCL/buffers/shared_buffer_access.hpp>

#include <gtest/gtest.h>

#include "plain_request.hpp"

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

TEST(Small_SharedBufferAccess, LetsTheHostWriteABuffer)
{
    int number = 1;
    int ends = 0;
    SharedBuffer* buffer = nullptr;
    ASSERT_EQ(create_buffer(plain_request(&number, sizeof(number), ends), buffer), Status::Ok);
    HostAccess* held = nullptr;
    void* address = nullptr;
    ASSERT_EQ(begin_host_access({buffer, 0, sizeof(number), true, true, true}, held, address),
              Status::Ok);
    EXPECT_EQ(address, &number);
    end_host_access(held);
    end_buffer(*buffer);
    EXPECT_EQ(ends, 1);
}

TEST(Small_SharedBufferAccess, TakesFinalDataOverWhateverItReturns)
{
    int number = 1;
    int ends = 0;
    int final_ends = 0;
    SharedBuffer* buffer = nullptr;
    ASSERT_EQ(create_buffer(plain_request(&number, sizeof(number), ends), buffer), Status::Ok);
    const auto count = [](void* data) noexcept
    {
        ++*static_cast<int*>(data);
    };
    EXPECT_EQ(set_final_data(*buffer, {&final_ends, nullptr, nullptr, count}), Status::Ok);
    EXPECT_EQ(final_ends, 0);
    EXPECT_EQ(set_final_data(*buffer, {}), Status::Ok);
    EXPECT_EQ(final_ends, 1);
    EXPECT_EQ(enable_final_data(*buffer, false), Status::Ok);
    end_buffer(*buffer);
}
