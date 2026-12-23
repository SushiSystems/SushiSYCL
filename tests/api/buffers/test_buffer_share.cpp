/**************************************************************************/
/* test_buffer_share.cpp                                                  */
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
 * @file test_buffer_share.cpp
 * @brief Tests that a share keeps a buffer.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#include <SushiSYCL/buffers/buffer_share.hpp>

#include <gtest/gtest.h>

#include <utility>

#include "plain_request.hpp"

using namespace SushiSYCL::Api;

TEST(Small_BufferShare, KeepsTheBufferAsLongAsACopyOfItLives)
{
    int number = 0;
    int ends = 0;
    SharedBuffer* buffer = nullptr;
    ASSERT_EQ(create_buffer(plain_request(&number, sizeof(number), ends), buffer),
              SushiSYCL::Status::Ok);
    {
        BufferShare share(*buffer);
        const BufferShare copy = share;
        const BufferShare moved = std::move(share);
        release_buffer(*buffer);
        EXPECT_EQ(ends, 0);
    }
    EXPECT_EQ(ends, 1);
}
