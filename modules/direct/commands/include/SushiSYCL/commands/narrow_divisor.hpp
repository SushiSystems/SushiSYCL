/**************************************************************************/
/* narrow_divisor.hpp                                                     */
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
 * @file narrow_divisor.hpp
 * @brief Divides 32-bit numbers by a divisor that is known before a launch.
 * @author Mustafa Garip
 * @see modules/direct/commands/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL
{
    /**
     * @brief Divides numbers of 32 bits by one divisor with a multiplication and two shifts.
     *
     * A GPU has no instruction for a division, and the factor is prepared once on the host.
     * @see docs/design/BACKENDS/README.md
     */
    class NarrowDivisor final
    {
        public:
            /// @brief Is the largest divisor, and one more than the largest number.
            static constexpr std::uint64_t K_LIMIT = std::uint64_t{1} << 32U;

            /// @brief Divides by 1.
            constexpr NarrowDivisor() noexcept = default;

            /// @brief Divides by @p divisor, which `quotient` takes from 1 to `K_LIMIT`.
            explicit constexpr NarrowDivisor(std::uint64_t divisor) noexcept
            {
                if (divisor == 0 || divisor > K_LIMIT)
                {
                    return;
                }
                std::uint32_t bits = 0;
                while ((std::uint64_t{1} << bits) < divisor)
                {
                    ++bits;
                }
                const std::uint64_t missing = (std::uint64_t{1} << bits) - divisor;
                factor_ = static_cast<std::uint32_t>((missing << 32U) / divisor + 1);
                first_shift_ = bits == 0 ? 0 : 1;
                last_shift_ = bits == 0 ? 0 : bits - 1;
            }

            /// @brief Returns how often the divisor fits into @p number.
            [[nodiscard]] constexpr std::uint32_t quotient(std::uint32_t number) const noexcept
            {
                const auto part =
                    static_cast<std::uint32_t>((std::uint64_t{factor_} * number) >> 32U);
                // The factor lacks its 33rd bit, which adds `number`; half of the rest cannot overflow.
                return (part + ((number - part) >> first_shift_)) >> last_shift_;
            }

        private:
            std::uint32_t factor_ = 1;
            std::uint32_t first_shift_ = 0;
            std::uint32_t last_shift_ = 0;
    };
} // namespace SushiSYCL
