/**************************************************************************/
/* compile_apply_to_operands.cpp                                          */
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
 * @file compile_apply_to_operands.cpp
 * @brief Checks that a function meets the numbers of each place.
 * @author Mustafa Garip
 * @see tests/api/math/README.md
 */

#include <SushiSYCL/math/apply_to_operands.hpp>

#include <SushiSYCL/memory_spaces/multi_ptr.hpp>
#include <SushiSYCL/vector_types/vec.hpp>

namespace ApplyToOperandsChecks
{
    using SushiSYCL::Api::apply_to_operands;
    using SushiSYCL::Api::apply_with_output;
    using SushiSYCL::Api::is_output_v;
    using sycl::vec;

    /// @brief Subtracts the second number from the first and writes their sum.
    struct Subtract
    {
            constexpr int operator()(int left, int right) const
            {
                return left - right;
            }

            constexpr int operator()(int left, int right, int& sum) const
            {
                sum = left + right;
                return left - right;
            }
    };

    static_assert(apply_to_operands<int>(Subtract{}, 5, 3) == 2);
    static_assert(apply_to_operands<vec<int, 2>>(Subtract{}, vec<int, 2>(5, 7), 3)[1] == 4);
    static_assert(apply_to_operands<vec<int, 2>>(Subtract{}, 9, vec<int, 2>(5, 7))[0] == 4);

    /// @brief Calls the function that has a second result for one number and for several.
    constexpr bool writes()
    {
        int sum = 0;
        const int difference = apply_with_output<int>(Subtract{}, &sum, 5, 3);
        vec<int, 2> sums(0);
        const auto differences =
            apply_with_output<vec<int, 2>>(Subtract{}, &sums, vec<int, 2>(5, 7), vec<int, 2>(1, 2));
        return difference == 2 && sum == 8 && differences[1] == 5 && sums[0] == 6 && sums[1] == 9;
    }
    static_assert(writes());

    using GlobalPointer = sycl::multi_ptr<float, sycl::access::address_space::global_space>;
    static_assert(is_output_v<float*, float> && is_output_v<GlobalPointer, float>);
    static_assert(!is_output_v<const float*, float> && !is_output_v<double*, float>);
    static_assert(!is_output_v<float, float>);
} // namespace ApplyToOperandsChecks
