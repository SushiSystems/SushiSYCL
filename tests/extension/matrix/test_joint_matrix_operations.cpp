/**************************************************************************/
/* test_joint_matrix_operations.cpp                                       */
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
 * @file test_joint_matrix_operations.cpp
 * @brief Checks the products of matrices on a device against the same products on the host.
 * @author Mustafa Garip
 * @see tests/extension/matrix/README.md
 */

#include <SushiSYCL/matrix/joint_matrix_operations.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

#include <SushiSYCL/index_space/nd_item.hpp>
#include <SushiSYCL/matrix/joint_matrix.hpp>
#include <SushiSYCL/memory_spaces/multi_ptr.hpp>
#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/vector_types/half.hpp>

#include "language_mode.hpp"
#include "matrix_device_test.hpp"
#include "shared_vector.hpp"

namespace matrix = sycl::ext::oneapi::experimental::matrix;
using matrix::layout;

namespace
{
    /// @brief Multiplies matrices on the default device.
    using Medium_JointMatrixOperations = MatrixChecks::MatrixDeviceTest;

    /// @brief Counts the rows and the columns of each matrix.
    constexpr std::size_t K_EDGE = 16;

    /// @brief Counts the elements between two lines, eight of which belong to no matrix.
    constexpr std::size_t K_STRIDE = 24;

    /// @brief Counts the elements each matrix lies in.
    constexpr std::size_t K_ELEMENTS = K_EDGE * K_STRIDE;

    /// @brief Returns @p address as an address of global memory.
    template <typename Element>
    auto global(Element* address)
    {
        return sycl::address_space_cast<sycl::access::address_space::global_space,
                                        sycl::access::decorated::no>(address);
    }

    /// @brief Adds the product of factors in the orders @p First and @p Second to @p Sum's sums.
    template <layout First, layout Second, layout Sum>
    struct AddsAProduct
    {
            sycl::half* first;  /**< Holds the first factor. */
            sycl::half* second; /**< Holds the second factor. */
            float* sums;        /**< Holds the sums in the order @p Sum. */

            void operator()(sycl::nd_item<1> item) const
            {
                using sycl::sub_group;
                using sycl::half;
                const sub_group group = item.get_sub_group();
                matrix::joint_matrix<sub_group, half, matrix::use::a, K_EDGE, K_EDGE, First> left;
                matrix::joint_matrix<sub_group, half, matrix::use::b, K_EDGE, K_EDGE, Second> right;
                matrix::joint_matrix<sub_group, float, matrix::use::accumulator, K_EDGE, K_EDGE> sum;
                joint_matrix_load(group, left, global(first), K_STRIDE);
                joint_matrix_load(group, right, global(second), K_STRIDE);
                joint_matrix_load(group, sum, global(sums), K_STRIDE, Sum);
                joint_matrix_mad(group, sum, left, right, sum);
                joint_matrix_store(group, sum, global(sums), K_STRIDE, Sum);
            }
    };

    /// @brief Fills three matrices and stores `first * second + sum`.
    struct AddsAProductOfFilledMatrices
    {
            float* sums; /**< Receives the sums by rows. */

            void operator()(sycl::nd_item<1> item) const
            {
                using sycl::half;
                using sycl::sub_group;
                constexpr layout K_ROWS = layout::row_major;
                const sub_group group = item.get_sub_group();
                matrix::joint_matrix<sub_group, half, matrix::use::a, K_EDGE, K_EDGE, K_ROWS> left;
                matrix::joint_matrix<sub_group, half, matrix::use::b, K_EDGE, K_EDGE, K_ROWS> right;
                matrix::joint_matrix<sub_group, float, matrix::use::accumulator, K_EDGE, K_EDGE> sum;
                joint_matrix_fill(group, left, 0.5F);
                joint_matrix_fill(group, right, 3.0F);
                joint_matrix_fill(group, sum, 7.0F);
                joint_matrix_mad(group, sum, left, right, sum);
                joint_matrix_store(group, sum, global(sums), K_EDGE, K_ROWS);
            }
    };

    /// @brief Returns the place of an element of a matrix in the order @p Order.
    template <layout Order>
    constexpr std::size_t place(std::size_t row, std::size_t column)
    {
        return Order == layout::row_major ? row * K_STRIDE + column : column * K_STRIDE + row;
    }

    /// @brief Returns @p sums with the product of @p first and @p second added on the host.
    template <layout First, layout Second, layout Sum>
    std::vector<float> add_on_the_host(const SharedVector<sycl::half>& first,
                                       const SharedVector<sycl::half>& second,
                                       std::vector<float> sums)
    {
        for (std::size_t row = 0; row < K_EDGE; ++row)
        {
            for (std::size_t column = 0; column < K_EDGE; ++column)
            {
                for (std::size_t depth = 0; depth < K_EDGE; ++depth)
                {
                    sums[place<Sum>(row, column)] +=
                        static_cast<float>(first[place<First>(row, depth)]) *
                        static_cast<float>(second[place<Second>(depth, column)]);
                }
            }
        }
        return sums;
    }

    /// @brief Expects the sums the host computes, and the elements between the lines unchanged.
    template <layout First, layout Second, layout Sum>
    void expect_the_product_of_the_host(sycl::queue& queue)
    {
        SharedVector<sycl::half> first = shared_vector(queue, K_ELEMENTS, sycl::half(0.0F));
        SharedVector<sycl::half> second = first;
        SharedVector<float> sums = shared_vector(queue, K_ELEMENTS, 0.0F);
        // Each number is a small integer, so the products and their sums are exact in both types.
        for (std::size_t index = 0; index < K_ELEMENTS; ++index)
        {
            first[index] = sycl::half(static_cast<float>(index % 7) - 3.0F);
            second[index] = sycl::half(static_cast<float>(index % 5) - 2.0F);
            sums[index] = static_cast<float>(index);
        }
        const std::vector<float> expected =
            add_on_the_host<First, Second, Sum>(first, second, on_host(sums));
        queue
            .parallel_for(sycl::nd_range<1>(32, 32),
                          AddsAProduct<First, Second, Sum>{first.data(), second.data(), sums.data()})
            .wait_and_throw();
        EXPECT_EQ(on_host(sums), expected);
    }
} // namespace

TEST_F(Medium_JointMatrixOperations, SY_IN_MODE(AddTheProductOfMatricesInEveryOrder))
{
    constexpr layout K_ROWS = layout::row_major;
    constexpr layout K_COLUMNS = layout::col_major;
    expect_the_product_of_the_host<K_ROWS, K_ROWS, K_ROWS>(queue());
    expect_the_product_of_the_host<K_ROWS, K_COLUMNS, K_ROWS>(queue());
    expect_the_product_of_the_host<K_COLUMNS, K_ROWS, K_COLUMNS>(queue());
    expect_the_product_of_the_host<K_COLUMNS, K_COLUMNS, K_COLUMNS>(queue());
}

TEST_F(Medium_JointMatrixOperations, SY_IN_MODE(FillEveryElement))
{
    SharedVector<float> sums = shared_vector(queue(), K_EDGE * K_EDGE, 0.0F);
    queue()
        .parallel_for(sycl::nd_range<1>(32, 32), AddsAProductOfFilledMatrices{sums.data()})
        .wait_and_throw();
    // 16 products of 0.5 and 3 are 24, and the sum was 7.
    EXPECT_EQ(on_host(sums), std::vector<float>(K_EDGE * K_EDGE, 31.0F));
}
