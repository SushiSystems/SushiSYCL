/**************************************************************************/
/* integer_functions.hpp                                                  */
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
 * @file integer_functions.hpp
 * @brief Declares the functions of integers.
 * @author Mustafa Garip
 * @see modules/api/math/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/device_math/integer_functions.hpp>
#include <SushiSYCL/math/apply_to_operands.hpp>
#include <SushiSYCL/math/operand_values.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
/// @brief Declares @p name of one, two or three operands that hold one integer or several.
#define SUSHISYCL_INTEGER_OF_1(name, Function)                                                     \
    template <typename GenInt, typename Result = SushiSYCL::Api::IntegerValues<GenInt>>            \
    [[nodiscard]] Result name(const GenInt& x) noexcept                                            \
    {                                                                                              \
        return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Function{}, x);    \
    }
#define SUSHISYCL_INTEGER_OF_2(name, Function)                                                     \
    template <typename GenInt1, typename GenInt2,                                                  \
              typename Result = SushiSYCL::Api::IntegerValues<GenInt1, GenInt2>>                   \
    [[nodiscard]] Result name(const GenInt1& x, const GenInt2& y) noexcept                         \
    {                                                                                              \
        return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Function{}, x, y); \
    }
#define SUSHISYCL_INTEGER_OF_3(name, Function)                                                     \
    template <typename GenInt1, typename GenInt2, typename GenInt3,                                \
              typename Result = SushiSYCL::Api::IntegerValues<GenInt1, GenInt2, GenInt3>>          \
    [[nodiscard]] Result name(const GenInt1& a, const GenInt2& b, const GenInt3& c) noexcept       \
    {                                                                                              \
        return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Function{}, a, b,  \
                                                         c);                                       \
    }

        SUSHISYCL_INTEGER_OF_1(abs, Abs)
        SUSHISYCL_INTEGER_OF_1(clz, Clz)
        SUSHISYCL_INTEGER_OF_1(ctz, Ctz)
        SUSHISYCL_INTEGER_OF_1(popcount, Popcount)

        SUSHISYCL_INTEGER_OF_2(abs_diff, AbsDiff)
        SUSHISYCL_INTEGER_OF_2(add_sat, AddSat)
        SUSHISYCL_INTEGER_OF_2(hadd, Hadd)
        SUSHISYCL_INTEGER_OF_2(mul_hi, MulHi)
        SUSHISYCL_INTEGER_OF_2(rhadd, Rhadd)
        SUSHISYCL_INTEGER_OF_2(rotate, Rotate)
        SUSHISYCL_INTEGER_OF_2(sub_sat, SubSat)

        SUSHISYCL_INTEGER_OF_3(mad_hi, MadHi)
        SUSHISYCL_INTEGER_OF_3(mad_sat, MadSat)

#undef SUSHISYCL_INTEGER_OF_1
#undef SUSHISYCL_INTEGER_OF_2
#undef SUSHISYCL_INTEGER_OF_3

        /// @brief Multiplies integers of 24 bits, each held by one of 32.
        template <typename Int32Bit1, typename Int32Bit2,
                  typename Result = SushiSYCL::Api::IntegerValues<Int32Bit1, Int32Bit2>,
                  std::enable_if_t<sizeof(SushiSYCL::Api::NumberOf<Int32Bit1>) == 4, int> = 0>
        [[nodiscard]] Result mul24(const Int32Bit1& x, const Int32Bit2& y) noexcept
        {
            return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Mul24{}, x, y);
        }

        /// @brief Multiplies integers of 24 bits, each held by one of 32, and adds one of 32.
        template <typename Int32Bit1, typename Int32Bit2, typename Int32Bit3,
                  typename Result = SushiSYCL::Api::IntegerValues<Int32Bit1, Int32Bit2, Int32Bit3>,
                  std::enable_if_t<sizeof(SushiSYCL::Api::NumberOf<Int32Bit1>) == 4, int> = 0>
        [[nodiscard]] Result mad24(const Int32Bit1& x, const Int32Bit2& y,
                                   const Int32Bit3& z) noexcept
        {
            return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Mad24{}, x, y,
                                                             z);
        }

        /// @brief Joins integers of up to 32 bits and unsigned ones into integers of twice the bits.
        template <typename High, typename Low, typename = SushiSYCL::Api::IntegerValues<High>,
                  typename HighBits = SushiSYCL::Api::NumberOf<High>,
                  typename LowBits = SushiSYCL::Api::NumberOf<Low>,
                  std::enable_if_t<sizeof(HighBits) <= 4 && sizeof(HighBits) == sizeof(LowBits) &&
                                       std::is_unsigned_v<LowBits> &&
                                       SushiSYCL::Api::are_alike_v<
                                           SushiSYCL::Api::ReplacedBy<High, LowBits>, Low>,
                                   int> = 0>
        [[nodiscard]] auto upsample(const High& hi, const Low& lo) noexcept
        {
            using Joined =
                SushiSYCL::Api::ReplacedBy<High, SushiSYCL::DeviceMath::ProductOf<HighBits>>;
            return SushiSYCL::Api::apply_to_operands<Joined>(SushiSYCL::DeviceMath::Upsample{}, hi,
                                                             lo);
        }
    } // namespace sushisycl_v0
} // namespace sycl
