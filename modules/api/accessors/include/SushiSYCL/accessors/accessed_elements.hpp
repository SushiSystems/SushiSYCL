/**************************************************************************/
/* accessed_elements.hpp                                                  */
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
 * @file accessed_elements.hpp
 * @brief Gives the elements of a buffer to an accessor.
 * @author Mustafa Garip
 * @see modules/api/accessors/README.md
 */

#pragma once

#include <cstddef>
#include <iterator>
#include <type_traits>

#include <SushiSYCL/access_modes/access_mode.hpp>
#include <SushiSYCL/accessors/element_iterator.hpp>
#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/linear_index.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/index_space/uniform_range.hpp>
#include <SushiSYCL/memory_spaces/element_slice.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Reaches a block of elements inside the elements of a buffer; accessors inherit it.
     *
     * @tparam Element The type of an element, which is `const` for an accessor that reads.
     * @tparam Dimensions 1, 2 or 3, or 0 for one element.
     */
    template <typename Element, int Dimensions>
    class AccessedElements
    {
        protected:
            static constexpr int K_STORED_DIMENSIONS = Dimensions == 0 ? 1 : Dimensions;

            using Extent = sycl::range<K_STORED_DIMENSIONS>;
            using Place = sycl::id<K_STORED_DIMENSIONS>;

        public:
            using value_type = Element;
            using reference = Element&;
            using const_reference = const Element&;
            using iterator =
                std::conditional_t<(Dimensions > 1), ElementIterator<Element, K_STORED_DIMENSIONS>,
                                   Element*>;
            using const_iterator =
                std::conditional_t<(Dimensions > 1),
                                   ElementIterator<const Element, K_STORED_DIMENSIONS>,
                                   const Element*>;
            using reverse_iterator = std::reverse_iterator<iterator>;
            using const_reverse_iterator = std::reverse_iterator<const_iterator>;
            using difference_type = std::ptrdiff_t;
            using size_type = std::size_t;

            /// @brief Returns how many bytes there are.
            [[nodiscard]] std::size_t byte_size() const noexcept
            {
                return size() * sizeof(Element);
            }

            /// @brief Returns how many elements there are.
            [[nodiscard]] std::size_t size() const noexcept
            {
                return shape_.size();
            }

            /// @brief Returns how many elements the largest accessor could have.
            [[nodiscard]] std::size_t max_size() const noexcept
            {
                return static_cast<std::size_t>(-1) / 2 / sizeof(Element);
            }

            /// @brief Returns whether there is no element.
            [[nodiscard]] bool empty() const noexcept
            {
                return size() == 0;
            }

            /// @brief Returns how many elements each dimension has.
            template <int Count = Dimensions, std::enable_if_t<(Count > 0), int> = 0>
            [[nodiscard]] sycl::range<Count> get_range() const noexcept
            {
                return shape_;
            }

            /// @brief Returns where the first element is in the buffer, 0 when that has no element.
            template <int Count = Dimensions, std::enable_if_t<(Count > 0), int> = 0>
            [[nodiscard]] sycl::id<Count> get_offset() const noexcept
            {
                sycl::id<Count> offset;
                if (extent_.size() == 0)
                {
                    return offset;
                }
                std::size_t rest = first_;
                for (int dimension = Count - 1; dimension > 0; --dimension)
                {
                    offset[dimension] = rest % extent_[dimension];
                    rest /= extent_[dimension];
                }
                offset[0] = rest;
                return offset;
            }

            /// @brief Returns the one element.
            template <int Count = Dimensions, std::enable_if_t<Count == 0, int> = 0>
            operator Element&() const noexcept
            {
                return *data_;
            }

            /// @brief Returns the element at @p index, counted from the first one of the accessor.
            /// @pre There is a dimension.
            [[nodiscard]] Element& operator[](Place index) const noexcept
            {
                static_assert(Dimensions > 0, "An accessor without dimensions has no index.");
                return data_[first_ + linear_index(index, extent_)];
            }

            /// @brief Returns what remains once the slowest dimension has the index @p index.
            template <int Count = Dimensions, std::enable_if_t<(Count > 1), int> = 0>
            [[nodiscard]] ElementSlice<Element, Count - 1>
            operator[](std::size_t index) const noexcept
            {
                std::size_t counts[Count] = {};
                for (int dimension = 0; dimension < Count; ++dimension)
                {
                    counts[dimension] = extent_[dimension];
                }
                return ElementSlice<Element, Count>(data_ + first_, counts)[index];
            }

            /// @brief Returns an iterator to the first element.
            [[nodiscard]] iterator begin() const noexcept
            {
                return iterator_at<iterator>(0);
            }

            /// @brief Returns the end of `begin`.
            [[nodiscard]] iterator end() const noexcept
            {
                return iterator_at<iterator>(size());
            }

            /// @brief Returns an iterator to the first element.
            [[nodiscard]] const_iterator cbegin() const noexcept
            {
                return iterator_at<const_iterator>(0);
            }

            /// @brief Returns the end of `cbegin`.
            [[nodiscard]] const_iterator cend() const noexcept
            {
                return iterator_at<const_iterator>(size());
            }

            /// @brief Returns an iterator from the last element backwards.
            [[nodiscard]] reverse_iterator rbegin() const noexcept
            {
                return reverse_iterator(end());
            }

            /// @brief Returns the end of `rbegin`.
            [[nodiscard]] reverse_iterator rend() const noexcept
            {
                return reverse_iterator(begin());
            }

            /// @brief Returns an iterator from the last element backwards.
            [[nodiscard]] const_reverse_iterator crbegin() const noexcept
            {
                return const_reverse_iterator(cend());
            }

            /// @brief Returns the end of `crbegin`.
            [[nodiscard]] const_reverse_iterator crend() const noexcept
            {
                return const_reverse_iterator(cbegin());
            }

        protected:
            /// @brief Reaches no element.
            AccessedElements() noexcept
                : extent_(uniform_range<K_STORED_DIMENSIONS>(0)),
                  shape_(uniform_range<K_STORED_DIMENSIONS>(0))
            {
            }

            /// @brief Reaches the @p shape elements from the place @p offset on in a buffer with
            /// @p extent elements, the first of which is at @p data.
            AccessedElements(Element* data, const Extent& extent, const Extent& shape,
                             const Place& offset) noexcept
                : extent_(extent), shape_(shape), first_(linear_index(offset, extent)), data_(data)
            {
            }

            /// @brief Reaches the elements @p other reaches.
            template <typename Other>
            AccessedElements(const AccessedElements<Other, Dimensions>& other) noexcept
                : extent_(other.extent_),
                  shape_(other.shape_),
                  first_(other.first_),
                  data_(other.data_)
            {
            }

            /// @brief Returns whether this reaches the elements @p other reaches.
            [[nodiscard]] bool reaches_same(const AccessedElements& other) const noexcept
            {
                return extent_ == other.extent_ && shape_ == other.shape_ &&
                       first_ == other.first_ && data_ == other.data_;
            }

            /// @brief Returns the address of the buffer's first element.
            [[nodiscard]] Element* data() const noexcept
            {
                return data_;
            }

            /// @brief Sets the address of the buffer's first element.
            void set_data(Element* data) noexcept
            {
                data_ = data;
            }

            /// @brief Returns how many elements each dimension of the buffer has.
            [[nodiscard]] const Extent& extent() const noexcept
            {
                return extent_;
            }

            /// @brief Returns how many elements each dimension of the block has.
            [[nodiscard]] const Extent& shape() const noexcept
            {
                return shape_;
            }

            /// @brief Returns how many elements of the buffer come before the block.
            [[nodiscard]] std::size_t first() const noexcept
            {
                return first_;
            }

        private:
            template <typename, int>
            friend class AccessedElements;

            /// @brief Returns the iterator to the element at @p position.
            template <typename Iterator>
            [[nodiscard]] Iterator iterator_at(std::size_t position) const noexcept
            {
                if constexpr (Dimensions > 1)
                {
                    return Iterator(data_ + first_, extent_, shape_, position);
                }
                else
                {
                    return data_ + first_ + position;
                }
            }

            Extent extent_;
            Extent shape_;
            std::size_t first_ = 0;
            // The last member, so that an accessor's stand-in follows it.
            Element* data_ = nullptr;
    };

    /// @brief Is the type of the elements of an accessor with the mode @p Mode.
    template <typename Data, sycl::access_mode Mode>
    using AccessedValue = std::conditional_t<Mode == sycl::access_mode::read, const Data, Data>;
} // namespace SushiSYCL::Api
