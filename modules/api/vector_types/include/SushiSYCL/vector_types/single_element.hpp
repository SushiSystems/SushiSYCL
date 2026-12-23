/**************************************************************************/
/* single_element.hpp                                                     */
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
 * @file single_element.hpp
 * @brief Lets a group of one element stand for that element.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/vector_types/element_traits.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Adds nothing to a group of several elements.
     *
     * @tparam Derived The group, which inherits this class and has `operator[]`.
     * @tparam Next The class this one adds to.
     */
    template <typename Derived, typename DataT, bool IsSingle, typename Next>
    class SingleElement : public Next
    {
    };

    /// @brief Is the case of one element, to which the group converts.
    template <typename Derived, typename DataT, typename Next>
    class SingleElement<Derived, DataT, true, Next> : public Next
    {
        public:
            /// @brief Returns the element.
            [[nodiscard]] constexpr operator DataT() const noexcept
            {
                return static_cast<const Derived&>(*this)[0];
            }

            /// @brief Returns the element converted to @p To.
            template <typename To,
                      std::enable_if_t<!std::is_same_v<To, DataT> && !is_group_v<To>, int> = 0,
                      typename = decltype(static_cast<To>(*static_cast<const DataT*>(nullptr)))>
            [[nodiscard]] constexpr explicit operator To() const noexcept
            {
                return static_cast<To>(static_cast<const Derived&>(*this)[0]);
            }
    };
} // namespace SushiSYCL::Api
