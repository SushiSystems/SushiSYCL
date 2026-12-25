/**************************************************************************/
/* test_backend_object.cpp                                                */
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
 * @file test_backend_object.cpp
 * @brief Tests that an object is returned as its own class and as no other.
 * @author Mustafa Garip
 * @see tests/runtime/backend_interface/README.md
 */

#include <SushiSYCL/backend_interface/backend_object.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/backend_interface/own_object.hpp>

using SushiSYCL::Status;
using namespace SushiSYCL::Runtime;

namespace
{
    /// @brief Is what a backend makes.
    class Part : public BackendObject
    {
    };

    /// @brief Is the part one backend makes.
    class FirstPart final : public OwnObject<FirstPart, Part>
    {
    };

    /// @brief Is the part another backend makes.
    class SecondPart final : public OwnObject<SecondPart, Part>
    {
    };
} // namespace

TEST(Small_BackendObject, IsReturnedAsItsOwnClass)
{
    FirstPart part;
    Part& seen = part;
    const Part& seen_only = part;
    EXPECT_EQ(seen.as_own<FirstPart>().value(), &part);
    EXPECT_EQ(seen_only.as_own<FirstPart>().value(), &part);
}

TEST(Small_BackendObject, IsForeignToEveryOtherClass)
{
    SecondPart part;
    Part& seen = part;
    const Part& seen_only = part;
    EXPECT_EQ(seen.as_own<FirstPart>().status(), Status::ForeignObject);
    EXPECT_EQ(seen_only.as_own<FirstPart>().status(), Status::ForeignObject);
}
