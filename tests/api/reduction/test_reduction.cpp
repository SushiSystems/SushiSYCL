/**************************************************************************/
/* test_reduction.cpp                                                     */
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
 * @file test_reduction.cpp
 * @brief Tests what `sycl::reduction` takes and refuses.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/reduction.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/group_algorithms/function_objects.hpp>

#include "largest_place.hpp"

using sycl::property::reduction::initialize_to_identity;

namespace
{
    /// @brief Returns what @p variable holds after a reduction to which nobody has added.
    template <typename Term, typename Value>
    Value finished(const Term& term, const Value& variable)
    {
        term.finish(term.start());
        return variable;
    }
} // namespace

TEST(Small_Reduction, KeepsWhatTheVariableHoldsUnlessToldOtherwise)
{
    int variable = 5;
    EXPECT_EQ(finished(sycl::reduction(&variable, sycl::multiplies<>()), variable), 5);
    EXPECT_EQ(finished(sycl::reduction(&variable, sycl::multiplies<>(), initialize_to_identity()),
                       variable),
              1);
}

TEST(Small_Reduction, StartsFromTheIdentityTheProgramGives)
{
    LargestPlace variable{5, 5};
    const auto term =
        sycl::reduction(&variable, LargestPlace{-1000, 0}, KeepLargest(), initialize_to_identity());
    EXPECT_EQ(finished(term, variable).number, -1000);
}

TEST(Small_Reduction, RefusesToStartFromAnIdentityNobodyKnows)
{
    LargestPlace variable{5, 5};
    try
    {
        static_cast<void>(sycl::reduction(&variable, KeepLargest(), initialize_to_identity()));
        FAIL() << "the reduction was made";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::invalid);
    }
}
