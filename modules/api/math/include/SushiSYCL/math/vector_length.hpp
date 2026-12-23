/**************************************************************************/
/* vector_length.hpp                                                      */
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
 * @file vector_length.hpp
 * @brief Computes the length of a vector whose squares leave the range of its numbers.
 * @author Mustafa Garip
 * @see modules/api/math/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/choice_functions.hpp>
#include <SushiSYCL/device_math/float_format.hpp>
#include <SushiSYCL/device_math/target_functions.hpp>
#include <SushiSYCL/math/apply_to_operands.hpp>
#include <SushiSYCL/math/operand_values.hpp>
#include <SushiSYCL/vector_types/element_traits.hpp>

namespace SushiSYCL::Api
{
    /// @brief Counts the numbers @p Operand holds.
    template <typename Operand>
    [[nodiscard]] constexpr int count_numbers() noexcept
    {
        if constexpr (is_group_v<Operand>)
        {
            return static_cast<int>(ElementTraits<Operand>::K_COUNT);
        }
        else
        {
            return 1;
        }
    }

    /// @brief Names the values of operands that hold a number, or 2, 3 or 4 of them.
    template <typename First, typename... Others>
    using GeometricValues = std::enable_if_t<!is_group_v<First> || (count_numbers<First>() >= 2 &&
                                                                    count_numbers<First>() <= 4),
                                             FloatValues<First, Others...>>;

    /// @brief Returns the sum of @p term for every place of the operands.
    template <typename Sum, int Count, typename Term>
    [[nodiscard]] constexpr Sum sum_terms(const Term& term) noexcept
    {
        Sum sum = term(0);
        for (int index = 1; index < Count; ++index)
        {
            sum += term(index);
        }
        return sum;
    }

    /**
     * @brief Finds the length of a vector and the power of two its numbers are divided by for it.
     *
     * The squares of large and small numbers are no numbers of the same type. Such a vector is
     * brought near 1 first; any other one takes the two steps that `sqrt(dot(p, p))` does.
     */
    template <typename Operand>
    class VectorLength
    {
        public:
            using Wide = DeviceMath::WideOf<NumberOf<Operand>>;

            /// @brief Measures @p vector, which outlives this object.
            explicit VectorLength(const Operand& vector) noexcept
                : vector_(vector),
                  exponent_(find_exponent(vector)),
                  scaled_(DeviceMath::Sqrt{}(sum_terms<Wide, count_numbers<Operand>()>(
                      [this](int index)
                      {
                          return scaled(index) * scaled(index);
                      })))
            {
            }

            /// @brief Returns the length.
            [[nodiscard]] NumberOf<Operand> value() const noexcept
            {
                return static_cast<NumberOf<Operand>>(
                    exponent_ == 0 ? scaled_ : DeviceMath::Ldexp{}(scaled_, exponent_));
            }

            /// @brief Returns @p vector divided by the length, or itself when that is 0.
            [[nodiscard]] ValuesOf<Operand> direction() const noexcept
            {
                const Wide divisor = scaled_ == 0 ? Wide(1) : scaled_;
                if (exponent_ == 0)
                {
                    return apply_to_operands<ValuesOf<Operand>>(
                        [divisor](auto number)
                        {
                            return DeviceMath::widened(number) / divisor;
                        },
                        vector_);
                }
                return apply_to_operands<ValuesOf<Operand>>(
                    [this, divisor](auto number)
                    {
                        return DeviceMath::Ldexp{}(DeviceMath::widened(number), -exponent_) /
                               divisor;
                    },
                    vector_);
            }

        private:
            /// @brief Returns 0 if the squares of @p vector fit, else the exponent of its largest
            /// number.
            [[nodiscard]] static int find_exponent(const Operand& vector) noexcept
            {
                using Format = DeviceMath::FloatFormat<Wide>;
                constexpr typename Format::Bits K_REACH = Format::K_BIAS / 2 - 2;
                constexpr Wide K_LARGEST = DeviceMath::number_of<Wide>((Format::K_BIAS + K_REACH)
                                                                       << Format::K_FRACTION_BITS);
                constexpr Wide K_SMALLEST = DeviceMath::number_of<Wide>((Format::K_BIAS - K_REACH)
                                                                        << Format::K_FRACTION_BITS);
                const auto& places = places_of(vector);
                Wide largest = 0;
                for (int index = 0; index < count_numbers<Operand>(); ++index)
                {
                    largest = DeviceMath::Max{}(
                        largest, DeviceMath::Fabs{}(DeviceMath::widened(places[index])));
                }
                const bool fits = largest >= K_SMALLEST && largest <= K_LARGEST;
                return fits || largest == 0 || DeviceMath::IsInf{}(largest)
                           ? 0
                           : DeviceMath::Ilogb{}(largest);
            }

            /// @brief Returns the number at the place @p index, brought near 1.
            [[nodiscard]] Wide scaled(int index) const noexcept
            {
                const Wide number = DeviceMath::widened(places_of(vector_)[index]);
                return exponent_ == 0 ? number : DeviceMath::Ldexp{}(number, -exponent_);
            }

            const Operand& vector_;
            int exponent_;
            Wide scaled_;
    };
} // namespace SushiSYCL::Api
