/**************************************************************************/
/* test_context_access.cpp                                                */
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
 * @file test_context_access.cpp
 * @brief Tests what the library's classes read from a context.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/context_access.hpp>

#include <gtest/gtest.h>

using SushiSYCL::Api::ContextAccess;

TEST(Medium_ContextAccess, ReturnsTheHandlerTheContextWasMadeWith)
{
    int calls = 0;
    const sycl::context with(
        [&calls](sycl::exception_list)
        {
            ++calls;
        });
    ContextAccess::handler_of(with)(sycl::exception_list({}));
    EXPECT_EQ(calls, 1);
    EXPECT_FALSE(ContextAccess::handler_of(sycl::context()));
}

TEST(Medium_ContextAccess, KnowsTheDevicesOfTheContext)
{
    const sycl::device target;
    EXPECT_TRUE(ContextAccess::holds(sycl::context(target), target));
}
