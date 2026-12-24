/**************************************************************************/
/* span_size.hpp                                                          */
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
 * @file span_size.hpp
 * @brief Declares how many elements a span shows, known to the compiler or not.
 * @author Mustafa Garip
 * @see modules/api/span/README.md
 */

#pragma once

#include <cstddef>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Is the extent of a span whose number of elements is known at run time alone.
        inline constexpr std::size_t dynamic_extent = static_cast<std::size_t>(-1);
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Holds nothing, as the type says that there are @p Extent elements.
    template <std::size_t Extent>
    class SpanSize
    {
        public:
            /// @brief Takes the number of elements, which is @p Extent.
            explicit constexpr SpanSize(std::size_t /*count*/) noexcept
            {
            }

            /// @brief Returns the number of elements.
            [[nodiscard]] constexpr std::size_t count() const noexcept
            {
                return Extent;
            }
    };

    /// @brief Holds a number of elements the type does not say.
    template <>
    class SpanSize<sycl::dynamic_extent>
    {
        public:
            /// @brief Holds @p count.
            explicit constexpr SpanSize(std::size_t count) noexcept : count_(count)
            {
            }

            /// @brief Returns the number of elements.
            [[nodiscard]] constexpr std::size_t count() const noexcept
            {
                return count_;
            }

        private:
            std::size_t count_;
    };
} // namespace SushiSYCL::Api
