/**************************************************************************/
/* span.hpp                                                               */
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
 * @file span.hpp
 * @brief Declares `sycl::span`, a view of elements that lie side by side.
 * @author Mustafa Garip
 * @see modules/api/span/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <iterator>
#include <type_traits>

#include <SushiSYCL/span/span_size.hpp>
#include <SushiSYCL/span/span_sources.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Shows elements that belong to someone else, as `std::span` of C++20 does.
         *
         * It is this class in every mode of the language, so sources of two modes agree on it.
         *
         * @tparam Extent The number of elements, or `dynamic_extent`.
         */
        template <typename ElementType, std::size_t Extent = dynamic_extent>
        class span : private SushiSYCL::Api::SpanSize<Extent>
        {
                using Size = SushiSYCL::Api::SpanSize<Extent>;

                /// @brief Says whether the type leaves the number of elements open.
                static constexpr bool K_IS_DYNAMIC = Extent == dynamic_extent;

            public:
                using element_type = ElementType;
                using value_type = std::remove_cv_t<ElementType>;
                using size_type = std::size_t;
                using difference_type = std::ptrdiff_t;
                using pointer = element_type*;
                using const_pointer = const element_type*;
                using reference = element_type&;
                using const_reference = const element_type&;
                using iterator = pointer;
                using reverse_iterator = std::reverse_iterator<iterator>;

                /// @brief Counts the elements, or is `dynamic_extent`.
                static constexpr size_type extent = Extent;

                /// @brief Shows no element.
                template <std::size_t Count = Extent,
                          std::enable_if_t<Count == 0 || Count == dynamic_extent, int> = 0>
                constexpr span() noexcept : Size(0)
                {
                }

                /// @brief Shows @p count elements from @p first on.
                /// @pre @p count is the extent, unless that is dynamic; here and below.
                template <typename Element,
                          std::enable_if_t<SushiSYCL::Api::is_shown_as_v<Element, ElementType> &&
                                               K_IS_DYNAMIC,
                                           int> = 0>
                constexpr span(Element* first, size_type count) noexcept : Size(count), data_(first)
                {
                }

                /// @brief Shows as above in a span of a fixed extent.
                template <typename Element,
                          std::enable_if_t<SushiSYCL::Api::is_shown_as_v<Element, ElementType> &&
                                               !K_IS_DYNAMIC,
                                           int> = 0>
                explicit constexpr span(Element* first, size_type count) noexcept
                    : Size(count), data_(first)
                {
                }

                /// @brief Shows the elements from @p first to the one before @p last.
                template <typename Element,
                          std::enable_if_t<SushiSYCL::Api::is_shown_as_v<Element, ElementType> &&
                                               K_IS_DYNAMIC,
                                           int> = 0>
                constexpr span(Element* first, Element* last) noexcept
                    : Size(static_cast<size_type>(last - first)), data_(first)
                {
                }

                /// @brief Shows as above in a span of a fixed extent.
                template <typename Element,
                          std::enable_if_t<SushiSYCL::Api::is_shown_as_v<Element, ElementType> &&
                                               !K_IS_DYNAMIC,
                                           int> = 0>
                explicit constexpr span(Element* first, Element* last) noexcept
                    : Size(static_cast<size_type>(last - first)), data_(first)
                {
                }

                /// @brief Shows the elements of @p elements.
                template <std::size_t Count,
                          std::enable_if_t<SushiSYCL::Api::fits_extent_v<Count, Extent>, int> = 0>
                constexpr span(element_type (&elements)[Count]) noexcept
                    : Size(Count), data_(elements)
                {
                }

                /// @brief Shows the elements of @p elements.
                template <typename Element, std::size_t Count,
                          std::enable_if_t<SushiSYCL::Api::fits_extent_v<Count, Extent> &&
                                               SushiSYCL::Api::is_shown_as_v<Element, ElementType>,
                                           int> = 0>
                constexpr span(std::array<Element, Count>& elements) noexcept
                    : Size(Count), data_(elements.data())
                {
                }

                /// @brief Shows the elements of @p elements, which stay as they are.
                template <
                    typename Element, std::size_t Count,
                    std::enable_if_t<SushiSYCL::Api::fits_extent_v<Count, Extent> &&
                                         SushiSYCL::Api::is_shown_as_v<const Element, ElementType>,
                                     int> = 0>
                constexpr span(const std::array<Element, Count>& elements) noexcept
                    : Size(Count), data_(elements.data())
                {
                }

                /// @brief Shows the elements of @p range, such as a `std::vector`.
                template <
                    typename Range,
                    std::enable_if_t<
                        SushiSYCL::Api::is_range_of_v<Range, ElementType> && K_IS_DYNAMIC, int> = 0>
                constexpr span(Range&& range) : Size(std::size(range)), data_(std::data(range))
                {
                }

                /// @brief Shows as above in a span of a fixed extent.
                /// @pre The range has as many elements.
                template <typename Range,
                          std::enable_if_t<SushiSYCL::Api::is_range_of_v<Range, ElementType> &&
                                               !K_IS_DYNAMIC,
                                           int> = 0>
                explicit constexpr span(Range&& range)
                    : Size(std::size(range)), data_(std::data(range))
                {
                }

                /// @brief Shows what @p other shows.
                template <typename Element, std::size_t Count,
                          std::enable_if_t<SushiSYCL::Api::fits_extent_v<Count, Extent> &&
                                               SushiSYCL::Api::is_shown_as_v<Element, ElementType>,
                                           int> = 0>
                constexpr span(const span<Element, Count>& other) noexcept
                    : Size(other.size()), data_(other.data())
                {
                }

                /// @brief Shows what @p other shows, in a span of a fixed extent.
                /// @pre The other one shows as many elements.
                template <typename Element, std::size_t Count,
                          std::enable_if_t<!SushiSYCL::Api::fits_extent_v<Count, Extent> &&
                                               Count == dynamic_extent &&
                                               SushiSYCL::Api::is_shown_as_v<Element, ElementType>,
                                           int> = 0>
                explicit constexpr span(const span<Element, Count>& other) noexcept
                    : Size(other.size()), data_(other.data())
                {
                }

                constexpr span(const span&) noexcept = default;
                constexpr span& operator=(const span&) noexcept = default;
                ~span() noexcept = default;

                /// @brief Returns the first @p Count elements.
                /// @pre There are as many, here and below.
                template <std::size_t Count>
                [[nodiscard]] constexpr span<element_type, Count> first() const
                {
                    static_assert(Count <= Extent, "A span has no more elements than its extent.");
                    return span<element_type, Count>(data_, Count);
                }

                /// @brief Returns the last @p Count elements.
                template <std::size_t Count>
                [[nodiscard]] constexpr span<element_type, Count> last() const
                {
                    static_assert(Count <= Extent, "A span has no more elements than its extent.");
                    return span<element_type, Count>(data_ + (size() - Count), Count);
                }

                /// @brief Returns @p Count elements behind the first @p Offset, or all of them.
                template <std::size_t Offset, std::size_t Count = dynamic_extent>
                [[nodiscard]] constexpr auto subspan() const
                {
                    static_assert(Offset <= Extent &&
                                      (Count == dynamic_extent || Count <= Extent - Offset),
                                  "A span has no more elements than its extent.");
                    constexpr std::size_t K_REST = K_IS_DYNAMIC ? dynamic_extent : Extent - Offset;
                    constexpr std::size_t K_EXTENT = Count != dynamic_extent ? Count : K_REST;
                    return span<element_type, K_EXTENT>(
                        data_ + Offset, Count != dynamic_extent ? Count : size() - Offset);
                }

                /// @brief Returns the first @p count elements.
                [[nodiscard]] constexpr span<element_type> first(size_type count) const
                {
                    return {data_, count};
                }

                /// @brief Returns the last @p count elements.
                [[nodiscard]] constexpr span<element_type> last(size_type count) const
                {
                    return {data_ + (size() - count), count};
                }

                /// @brief Returns @p count elements behind the first @p offset, or all of them.
                [[nodiscard]] constexpr span<element_type>
                subspan(size_type offset, size_type count = dynamic_extent) const
                {
                    return {data_ + offset, count != dynamic_extent ? count : size() - offset};
                }

                /// @brief Returns the number of elements.
                [[nodiscard]] constexpr size_type size() const noexcept
                {
                    return Size::count();
                }

                /// @brief Returns the number of bytes of the elements.
                [[nodiscard]] constexpr size_type size_bytes() const noexcept
                {
                    return size() * sizeof(element_type);
                }

                /// @brief Returns whether there is no element.
                [[nodiscard]] constexpr bool empty() const noexcept
                {
                    return size() == 0;
                }

                /// @brief Returns the element at @p index.
                /// @pre There is one, here and below.
                [[nodiscard]] constexpr reference operator[](size_type index) const
                {
                    return data_[index];
                }

                /// @brief Returns the first element.
                [[nodiscard]] constexpr reference front() const
                {
                    return data_[0];
                }

                /// @brief Returns the last element.
                [[nodiscard]] constexpr reference back() const
                {
                    return data_[size() - 1];
                }

                /// @brief Returns the address of the first element.
                [[nodiscard]] constexpr pointer data() const noexcept
                {
                    return data_;
                }

                /// @brief Returns where the elements begin.
                [[nodiscard]] constexpr iterator begin() const noexcept
                {
                    return data_;
                }

                /// @brief Returns where the elements end.
                [[nodiscard]] constexpr iterator end() const noexcept
                {
                    return data_ + size();
                }

                /// @brief Returns where the elements begin, seen from the last one.
                [[nodiscard]] constexpr reverse_iterator rbegin() const noexcept
                {
                    return reverse_iterator(end());
                }

                /// @brief Returns where the elements end, seen from the last one.
                [[nodiscard]] constexpr reverse_iterator rend() const noexcept
                {
                    return reverse_iterator(begin());
                }

            private:
                pointer data_ = nullptr;
        };

        /// @brief Shows elements whose number is known at run time.
        template <typename Element, typename EndOrSize>
        span(Element*, EndOrSize) -> span<Element>;

        /// @brief Shows the elements of an array.
        template <typename Element, std::size_t Count>
        span(Element (&)[Count]) -> span<Element, Count>;

        /// @brief Shows the elements of a `std::array`.
        template <typename Element, std::size_t Count>
        span(std::array<Element, Count>&) -> span<Element, Count>;

        /// @brief Shows the elements of a constant `std::array`.
        template <typename Element, std::size_t Count>
        span(const std::array<Element, Count>&) -> span<const Element, Count>;

        /// @brief Shows the elements of a range.
        template <typename Range>
        span(Range&&) -> span<SushiSYCL::Api::RangeElement<Range>>;
    } // namespace sushisycl_v0
} // namespace sycl
