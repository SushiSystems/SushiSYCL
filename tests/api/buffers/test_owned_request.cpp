/**************************************************************************/
/* test_owned_request.cpp                                                 */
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
 * @file test_owned_request.cpp
 * @brief Tests who destroys the callbacks of a request.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#include <SushiSYCL/buffers/owned_request.hpp>

#include <gtest/gtest.h>

using SushiSYCL::Api::OwnedRequest;

namespace
{
    /// @brief Gives @p request callbacks that count their end in @p ends.
    void count_ends(OwnedRequest& request, int& ends)
    {
        const auto count = [](void* data) noexcept
        {
            ++*static_cast<int*>(data);
        };
        request->host_memory = {&ends, nullptr, count};
        request->final_data = {&ends, nullptr, nullptr, count};
    }
} // namespace

TEST(Small_OwnedRequest, DestroysCallbacksNobodyHasTaken)
{
    int ends = 0;
    {
        OwnedRequest request;
        count_ends(request, ends);
    }
    EXPECT_EQ(ends, 2);
}

TEST(Small_OwnedRequest, LeavesThemToTheBuffer)
{
    int ends = 0;
    {
        OwnedRequest request;
        count_ends(request, ends);
        request.release();
    }
    EXPECT_EQ(ends, 0);
}
