/**************************************************************************/
/* test_matrix_fragment.cpp                                               */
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
 * @file test_matrix_fragment.cpp
 * @brief Tests the fragments on a target that multiplies in loops and on one without matrix units.
 * @author Mustafa Garip
 * @see tests/extension/matrix/README.md
 */

#include <gtest/gtest.h>

#include <SushiSYCL/matrix/matrix_fragment.hpp>

#include <array>
#include <stdexcept>
#include <string>

#include "array_target.hpp"

using MatrixChecks::ArrayTarget;
using MatrixChecks::PlainTarget;
using SushiSYCL::Extension::MatrixFragment;
using SushiSYCL::Extension::MatrixLayout;
using SushiSYCL::Extension::MatrixUse;

namespace
{
    /// @brief Is a factor of 2 by 2 elements in the order @p Layout.
    template <MatrixUse Use, MatrixLayout Layout>
    using Factor = MatrixFragment<ArrayTarget, sycl::half, Use, 2, 2, Layout>;

    using Sum =
        MatrixFragment<ArrayTarget, float, MatrixUse::accumulator, 2, 2, MatrixLayout::dynamic>;

    using PlainSum =
        MatrixFragment<PlainTarget, float, MatrixUse::accumulator, 16, 16, MatrixLayout::dynamic>;

    /// @brief Returns the name of the operation that @p call was refused.
    template <typename Call>
    std::string refusal_of(Call call)
    {
        try
        {
            call();
        }
        catch (const std::runtime_error& refused)
        {
            return refused.what();
        }
        return "nothing was refused";
    }
} // namespace

TEST(Small_MatrixFragment, MultipliesFactorsOfBothOrdersAndAddsTheSum)
{
    const std::array<sycl::half, 6> rows{1.0F, 2.0F, 0.0F, 3.0F, 4.0F, 0.0F};
    const std::array<sycl::half, 4> columns{5.0F, 6.0F, 7.0F, 8.0F};
    const std::array<float, 4> sums{100.0F, 200.0F, 300.0F, 400.0F};
    Factor<MatrixUse::a, MatrixLayout::row_major> first;
    Factor<MatrixUse::b, MatrixLayout::col_major> second;
    Sum sum;
    first.load(rows.data(), 3, MatrixLayout::row_major);
    second.load(columns.data(), 2, MatrixLayout::col_major);
    sum.load(sums.data(), 2, MatrixLayout::row_major);
    sum.set_product(first, second, sum);

    // [1 2; 3 4] * [5 7; 6 8] = [17 23; 39 53]
    std::array<float, 4> by_rows{};
    sum.store(by_rows.data(), 2, MatrixLayout::row_major);
    EXPECT_EQ(by_rows, (std::array<float, 4>{117.0F, 223.0F, 339.0F, 453.0F}));
    std::array<float, 4> by_columns{};
    sum.store(by_columns.data(), 2, MatrixLayout::col_major);
    EXPECT_EQ(by_columns, (std::array<float, 4>{117.0F, 339.0F, 223.0F, 453.0F}));
}

TEST(Small_MatrixFragment, FillsEveryElement)
{
    Factor<MatrixUse::a, MatrixLayout::row_major> halves;
    Factor<MatrixUse::b, MatrixLayout::row_major> twos;
    Sum sum;
    halves.fill(0.5F);
    twos.fill(2.0F);
    sum.fill(3.0F);
    sum.set_product(halves, twos, sum);
    std::array<float, 4> stored{};
    sum.store(stored.data(), 2, MatrixLayout::row_major);
    EXPECT_EQ(stored, (std::array<float, 4>{5.0F, 5.0F, 5.0F, 5.0F}));
}

TEST(Small_MatrixFragment, RefusesAnAccumulatorInPackedRows)
{
    Sum sum;
    std::array<float, 4> stored{};
    EXPECT_EQ(refusal_of(
                  [&]
                  {
                      sum.load(stored.data(), 2, MatrixLayout::ext_intel_packed);
                  }),
              "joint_matrix_load of a sum by packed rows");
    EXPECT_EQ(refusal_of(
                  [&]
                  {
                      sum.store(stored.data(), 2, MatrixLayout::ext_intel_packed);
                  }),
              "joint_matrix_store of a sum by packed rows");
}

TEST(Small_MatrixFragment, NamesTheOperationATargetWithoutMatrixUnitsRefuses)
{
    PlainSum sum;
    float element = 0.0F;
    EXPECT_EQ(refusal_of(
                  [&]
                  {
                      sum.fill(0.0F);
                  }),
              "joint_matrix_fill");
    EXPECT_EQ(refusal_of(
                  [&]
                  {
                      sum.load(&element, 1, MatrixLayout::row_major);
                  }),
              "joint_matrix_load");
    EXPECT_EQ(refusal_of(
                  [&]
                  {
                      sum.store(&element, 1, MatrixLayout::row_major);
                  }),
              "joint_matrix_store");
    EXPECT_EQ(refusal_of(
                  [&]
                  {
                      sum.set_product(sum, sum, sum);
                  }),
              "joint_matrix_mad");
}
