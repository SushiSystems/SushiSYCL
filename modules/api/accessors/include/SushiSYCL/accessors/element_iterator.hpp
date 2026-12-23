/**************************************************************************/
/* element_iterator.hpp                                                   */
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
 * @file element_iterator.hpp
 * @brief Walks over the elements of an accessor with two or three dimensions.
 * @author Mustafa Garip
 * @see modules/api/accessors/README.md
 */

#pragma once

#include <cstddef>
#include <iterator>
#include <type_traits>

#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/linear_index.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/index_space/uniform_range.hpp>

namespace SushiSYCL::Api
{
    /// @brief Walks over a block of elements inside a larger one, the last dimension fastest.
    template <typename Element, int Dimensions>
    class ElementIterator final
    {
        public:
            using iterator_category = std::random_access_iterator_tag;
            using value_type = std::remove_cv_t<Element>;
            using difference_type = std::ptrdiff_t;
            using pointer = Element*;
            using reference = Element&;

            /// @brief Points to nothing.
            constexpr ElementIterator() noexcept
                : extent_(uniform_range<Dimensions>(0)), shape_(uniform_range<Dimensions>(0))
            {
            }

            /// @brief Points to the element at @p position of the block with @p shape elements from
            /// @p first on, inside one with @p extent elements.
            constexpr ElementIterator(Element* first, const sycl::range<Dimensions>& extent,
                                      const sycl::range<Dimensions>& shape,
                                      std::size_t position) noexcept
                : first_(first),
                  extent_(extent),
                  shape_(shape),
                  position_(static_cast<std::ptrdiff_t>(position))
            {
            }

            /// @brief Returns the same place among elements that are `const`.
            constexpr operator ElementIterator<const Element, Dimensions>() const noexcept
            {
                return {first_, extent_, shape_, static_cast<std::size_t>(position_)};
            }

            /// @brief Returns the element.
            [[nodiscard]] constexpr Element& operator*() const noexcept
            {
                return (*this)[0];
            }

            /// @brief Returns the address of the element.
            [[nodiscard]] constexpr Element* operator->() const noexcept
            {
                return &**this;
            }

            /// @brief Returns the element @p distance places further on.
            [[nodiscard]] constexpr Element& operator[](std::ptrdiff_t distance) const noexcept
            {
                auto rest = static_cast<std::size_t>(position_ + distance);
                sycl::id<Dimensions> place;
                for (int dimension = Dimensions - 1; dimension > 0; --dimension)
                {
                    place[dimension] = rest % shape_[dimension];
                    rest /= shape_[dimension];
                }
                place[0] = rest;
                return first_[linear_index(place, extent_)];
            }

            constexpr ElementIterator& operator+=(std::ptrdiff_t distance) noexcept
            {
                position_ += distance;
                return *this;
            }

            constexpr ElementIterator& operator-=(std::ptrdiff_t distance) noexcept
            {
                return *this += -distance;
            }

            constexpr ElementIterator& operator++() noexcept
            {
                return *this += 1;
            }

            constexpr ElementIterator& operator--() noexcept
            {
                return *this += -1;
            }

            constexpr ElementIterator operator++(int) noexcept
            {
                const ElementIterator before = *this;
                ++*this;
                return before;
            }

            constexpr ElementIterator operator--(int) noexcept
            {
                const ElementIterator before = *this;
                --*this;
                return before;
            }

            friend constexpr ElementIterator operator+(ElementIterator left,
                                                       std::ptrdiff_t distance) noexcept
            {
                return left += distance;
            }

            friend constexpr ElementIterator operator+(std::ptrdiff_t distance,
                                                       ElementIterator right) noexcept
            {
                return right += distance;
            }

            friend constexpr ElementIterator operator-(ElementIterator left,
                                                       std::ptrdiff_t distance) noexcept
            {
                return left -= distance;
            }

            friend constexpr std::ptrdiff_t operator-(const ElementIterator& left,
                                                      const ElementIterator& right) noexcept
            {
                return left.position_ - right.position_;
            }

            friend constexpr bool operator==(const ElementIterator& left,
                                             const ElementIterator& right) noexcept
            {
                return left.position_ == right.position_;
            }

            friend constexpr bool operator!=(const ElementIterator& left,
                                             const ElementIterator& right) noexcept
            {
                return left.position_ != right.position_;
            }

            friend constexpr bool operator<(const ElementIterator& left,
                                            const ElementIterator& right) noexcept
            {
                return left.position_ < right.position_;
            }

            friend constexpr bool operator>(const ElementIterator& left,
                                            const ElementIterator& right) noexcept
            {
                return right < left;
            }

            friend constexpr bool operator<=(const ElementIterator& left,
                                             const ElementIterator& right) noexcept
            {
                return !(right < left);
            }

            friend constexpr bool operator>=(const ElementIterator& left,
                                             const ElementIterator& right) noexcept
            {
                return !(left < right);
            }

        private:
            Element* first_ = nullptr;
            sycl::range<Dimensions> extent_;
            sycl::range<Dimensions> shape_;
            std::ptrdiff_t position_ = 0;
    };
} // namespace SushiSYCL::Api
