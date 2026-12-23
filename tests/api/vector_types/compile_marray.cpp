/**************************************************************************/
/* compile_marray.cpp                                                     */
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
 * @file compile_marray.cpp
 * @brief Checks how a math array is made and gone through.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/marray.hpp>

#include <type_traits>

namespace MarrayChecks
{
    using sycl::marray;

    static_assert(sizeof(marray<float, 3>) == 12 && alignof(marray<float, 3>) == 4);
    static_assert(std::is_trivially_copyable_v<marray<float, 3>>);
    static_assert(std::is_trivially_default_constructible_v<marray<float, 3>>);
    static_assert(!std::is_convertible_v<float, marray<float, 2>>);

    static_assert(marray<int, 5>(3)[4] == 3 && marray<int, 5>::size() == 5);
    static_assert(marray<int, 4>(1, marray<int, 2>(2, 3), 4)[2] == 3);
    static_assert(std::is_same_v<marray<int, 2>::iterator, int*>);
    static_assert(std::is_same_v<marray<int, 2>::const_reference, const int&>);

    /// @brief Writes with a loop and reads with another.
    constexpr int sum_of_doubled()
    {
        marray<int, 3> numbers(1, 2, 3);
        for (int& number : numbers)
        {
            number *= 2;
        }
        const marray<int, 3> doubled = numbers;
        int sum = 0;
        for (const int number : doubled)
        {
            sum += number;
        }
        return sum;
    }
    static_assert(sum_of_doubled() == 12);

    /// @brief Assigns one of its own elements to every place.
    constexpr bool assigns()
    {
        marray<int, 3> numbers(1, 2, 3);
        numbers = numbers[1];
        return numbers[0] == 2 && numbers[1] == 2 && numbers[2] == 2;
    }
    static_assert(assigns());
} // namespace MarrayChecks
