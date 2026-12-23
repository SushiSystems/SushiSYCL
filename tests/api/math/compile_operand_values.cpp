/**************************************************************************/
/* compile_operand_values.cpp                                             */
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
 * @file compile_operand_values.cpp
 * @brief Checks which operands a function takes together.
 * @author Mustafa Garip
 * @see tests/api/math/README.md
 */

#include <SushiSYCL/math/operand_values.hpp>

#include <type_traits>

#include <SushiSYCL/vector_types/half.hpp>
#include <SushiSYCL/vector_types/marray.hpp>
#include <SushiSYCL/vector_types/vec.hpp>

namespace OperandValuesChecks
{
    using namespace SushiSYCL::Api;
    using sycl::marray;
    using sycl::vec;
    using View = Swizzle<const float, 1, 0>;

    /// @brief Is true for operands that @p Values accepts.
    template <template <typename...> class Values, typename Always, typename... Operands>
    constexpr bool K_TAKES = false;
    template <template <typename...> class Values, typename... Operands>
    constexpr bool K_TAKES<Values, std::void_t<Values<Operands...>>, Operands...> = true;

    static_assert(std::is_same_v<ValuesOf<View>, vec<float, 2>> &&
                  std::is_same_v<ValuesOf<int>, int>);
    static_assert(std::is_same_v<NumberOf<View>, float> && std::is_same_v<NumberOf<int>, int>);
    static_assert(std::is_same_v<ReplacedBy<View, int>, vec<int, 2>>);
    static_assert(std::is_same_v<ReplacedBy<marray<float, 5>, bool>, marray<bool, 5>>);
    static_assert(std::is_same_v<ReplacedBy<float, int>, int>);

    static_assert(K_TAKES<FloatValues, void, View, vec<float, 2>>);
    static_assert(K_TAKES<FloatValues, void, sycl::half> &&
                  K_TAKES<FloatValues, void, double, double>);
    static_assert(!K_TAKES<FloatValues, void, int> && !K_TAKES<FloatValues, void, float, double>);
    static_assert(!K_TAKES<FloatValues, void, vec<float, 2>, vec<float, 3>>);
    static_assert(!K_TAKES<FloatValues, void, vec<float, 2>, marray<float, 2>>);

    static_assert(K_TAKES<FloatGroup, void, vec<double, 2>> && !K_TAKES<FloatGroup, void, double>);
    static_assert(K_TAKES<SingleFloatGroup, void, View>);
    static_assert(!K_TAKES<SingleFloatGroup, void, vec<double, 2>>);

    static_assert(K_TAKES<IntegerValues, void, char> && K_TAKES<IntegerValues, void, vec<long, 2>>);
    static_assert(!K_TAKES<IntegerValues, void, bool> && !K_TAKES<IntegerValues, void, View>);
    static_assert(K_TAKES<NumberValues, void, int, int> && K_TAKES<NumberValues, void, View>);
    static_assert(!K_TAKES<NumberValues, void, marray<bool, 2>>);
    static_assert(K_TAKES<NumberGroup, void, marray<int, 3>> && !K_TAKES<NumberGroup, void, int>);
} // namespace OperandValuesChecks
