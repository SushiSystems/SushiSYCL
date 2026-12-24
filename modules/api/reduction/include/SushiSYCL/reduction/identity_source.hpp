/**************************************************************************/
/* identity_source.hpp                                                    */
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
 * @file identity_source.hpp
 * @brief Declares where a reduction gets its identity from.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/group_algorithms/known_identity.hpp>
#include <SushiSYCL/reduction/partial_value.hpp>

namespace SushiSYCL::Api
{
    /// @brief Takes the identity the library knows for @p Operator.
    template <typename Value, typename Operator>
    struct KnownIdentity
    {
            using Partial = SeededPartial<Value>;

            static constexpr bool K_HAS_VALUE = true;

            /// @brief Returns the identity.
            [[nodiscard]] constexpr Value value() const
            {
                return sycl::known_identity_v<Operator, Value>;
            }

            /// @brief Returns a partial value that changes nothing.
            [[nodiscard]] constexpr Partial start() const
            {
                return Partial(value());
            }
    };

    /// @brief Holds the identity the program gave.
    template <typename Value>
    struct GivenIdentity
    {
            using Partial = SeededPartial<Value>;

            static constexpr bool K_HAS_VALUE = true;

            Value identity; /**< Holds the identity. */

            /// @brief Returns the identity.
            [[nodiscard]] constexpr Value value() const
            {
                return identity;
            }

            /// @brief Returns a partial value that changes nothing.
            [[nodiscard]] constexpr Partial start() const
            {
                return Partial(identity);
            }
    };

    /// @brief Stands for an operator whose identity nobody knows.
    template <typename Value>
    struct NoIdentity
    {
            using Partial = OptionalPartial<Value>;

            static constexpr bool K_HAS_VALUE = false;

            /// @brief Returns a partial value without a value.
            [[nodiscard]] Partial start() const
            {
                return Partial();
            }
    };

    /// @brief Is where a reduction gets its identity from when the program gives none.
    template <typename Value, typename Operator>
    using DefaultIdentity = std::conditional_t<sycl::has_known_identity_v<Operator, Value>,
                                               KnownIdentity<Value, Operator>, NoIdentity<Value>>;
} // namespace SushiSYCL::Api
