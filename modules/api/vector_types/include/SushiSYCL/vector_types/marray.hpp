/**************************************************************************/
/* marray.hpp                                                             */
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
 * @file marray.hpp
 * @brief Declares the array of numbers that has operators.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/vector_types/element_operators.hpp>
#include <SushiSYCL/vector_types/group_parts.hpp>
#include <SushiSYCL/vector_types/single_element.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Holds any number of elements, on which the operators act one by one.
         *
         * It has the size and the alignment of an array of the elements.
         *
         * @tparam DataT An arithmetic type or `half`.
         */
        template <typename DataT, std::size_t NumElements>
        class marray : public SushiSYCL::Api::SingleElement<marray<DataT, NumElements>, DataT,
                                                            NumElements == 1,
                                                            SushiSYCL::Api::ElementOperators>
        {
                static_assert(NumElements > 0, "a sycl::marray has at least one element");

            public:
                using value_type = DataT;
                using reference = DataT&;
                using const_reference = const DataT&;
                using iterator = DataT*;
                using const_iterator = const DataT*;

                /// @brief Leaves the elements without a value, as an array does.
                marray() = default;

                /// @brief Holds @p arg at every place.
                explicit constexpr marray(const DataT& arg) noexcept : elements_{}
                {
                    *this = arg;
                }

                /// @brief Holds the values and the elements of the arrays @p args one after another.
                /// @tparam ArgTN Give together exactly the elements of this array.
                template <typename... ArgTN,
                          std::enable_if_t<SushiSYCL::Api::are_parts_v<marray, ArgTN...>, int> = 0>
                constexpr marray(const ArgTN&... args) noexcept : elements_{}
                {
                    SushiSYCL::Api::fill_from_parts(*this, args...);
                }

                /// @brief Writes @p rhs to every place.
                constexpr marray& operator=(const DataT& rhs) noexcept
                {
                    const DataT value = rhs;
                    for (DataT& element : elements_)
                    {
                        element = value;
                    }
                    return *this;
                }

                /// @brief Returns the number of elements.
                [[nodiscard]] static constexpr std::size_t size() noexcept
                {
                    return NumElements;
                }

                /// @brief Returns the element at the place @p index.
                [[nodiscard]] constexpr reference operator[](std::size_t index) noexcept
                {
                    return elements_[index];
                }

                /// @brief Returns the element at the place @p index.
                [[nodiscard]] constexpr const_reference operator[](std::size_t index) const noexcept
                {
                    return elements_[index];
                }

                /// @brief Returns the address of the first element.
                [[nodiscard]] constexpr iterator begin() noexcept
                {
                    return elements_;
                }

                /// @brief Returns the address of the first element.
                [[nodiscard]] constexpr const_iterator begin() const noexcept
                {
                    return elements_;
                }

                /// @brief Returns the address after the last element.
                [[nodiscard]] constexpr iterator end() noexcept
                {
                    return elements_ + NumElements;
                }

                /// @brief Returns the address after the last element.
                [[nodiscard]] constexpr const_iterator end() const noexcept
                {
                    return elements_ + NumElements;
                }

            private:
                DataT elements_[NumElements];
        };
    } // namespace sushisycl_v0
} // namespace sycl
