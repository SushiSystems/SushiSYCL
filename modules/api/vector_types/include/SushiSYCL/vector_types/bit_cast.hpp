/**************************************************************************/
/* bit_cast.hpp                                                           */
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
 * @file bit_cast.hpp
 * @brief Declares the reading of an object's bytes as another type.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

#include <type_traits>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Returns the object of type @p To that has the bytes of @p from.
        template <typename To, typename From,
                  std::enable_if_t<sizeof(To) == sizeof(From) && std::is_trivially_copyable_v<To> &&
                                       std::is_trivially_copyable_v<From>,
                                   int> = 0>
        [[nodiscard]] constexpr To bit_cast(const From& from) noexcept
        {
            return __builtin_bit_cast(To, from);
        }
    } // namespace sushisycl_v0
} // namespace sycl
