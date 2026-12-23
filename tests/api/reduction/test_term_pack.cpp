/**************************************************************************/
/* test_term_pack.cpp                                                     */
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
 * @file test_term_pack.cpp
 * @brief Tests several reductions of one kernel.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/term_pack.hpp>

#include <gtest/gtest.h>

#include <type_traits>

#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/reduction/reduction.hpp>

using SushiSYCL::Api::TermPack;

TEST(Small_TermPack, GivesEachReductionItsOwnReducerInOrder)
{
    int sum = 1;
    int most = 2;
    double product = 3;
    const auto sums = sycl::reduction(&sum, sycl::plus<>());
    const auto maxima = sycl::reduction(&most, sycl::maximum<>());
    const auto products = sycl::reduction(&product, sycl::multiplies<>());
    const TermPack<std::remove_const_t<decltype(sums)>, std::remove_const_t<decltype(maxima)>,
                   std::remove_const_t<decltype(products)>>
        terms(sums, maxima, products);
    auto total = terms.start();
    auto later = terms.start();
    const auto add = [](auto& add_to_sum, auto& add_to_most, auto& add_to_product)
    {
        add_to_sum += 10;
        add_to_most.combine(20);
        add_to_product *= 0.5;
    };
    terms.with_reducers(total, add);
    terms.with_reducers(later, add);
    terms.merge(total, later);
    terms.finish(total);
    EXPECT_EQ(sum, 21);
    EXPECT_EQ(most, 20);
    EXPECT_EQ(product, 0.75);
}
