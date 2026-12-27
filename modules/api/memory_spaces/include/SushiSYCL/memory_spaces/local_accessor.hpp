/**************************************************************************/
/* local_accessor.hpp                                                     */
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
 * @file local_accessor.hpp
 * @brief Declares the local memory a command group asks for.
 * @author Mustafa Garip
 * @see modules/api/memory_spaces/README.md
 */

#pragma once

#include <cstddef>
#include <functional>
#include <iterator>
#include <type_traits>
#include <utility>

#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/linear_index.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/index_space/uniform_range.hpp>
#include <SushiSYCL/memory_spaces/element_slice.hpp>
#include <SushiSYCL/memory_spaces/local_memory_plan.hpp>
#include <SushiSYCL/memory_spaces/multi_ptr.hpp>
#include <SushiSYCL/properties/property_list.hpp>
#include <SushiSYCL/target_contract/local_alignment.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Is memory each work-group of a launch has for itself; a kernel captures it.
         *
         * The memory is there in a kernel with work-groups alone, and its values are not set.
         *
         * @tparam Element A type whose bytes can be copied.
         * @tparam Dimensions 1, 2 or 3, or 0 for one element.
         */
        template <typename Element, int Dimensions = 1>
        class local_accessor
        {
                static_assert(alignof(Element) <= SushiSYCL::K_DYNAMIC_LOCAL_ALIGNMENT,
                              "Local memory is aligned to 128 bytes at most.");

                static constexpr int K_STORED_DIMENSIONS = Dimensions == 0 ? 1 : Dimensions;
                using Extent = range<K_STORED_DIMENSIONS>;

            public:
                using value_type = Element;
                using reference = Element&;
                using const_reference = const Element&;
                using iterator = Element*;
                using const_iterator = const Element*;
                using reverse_iterator = std::reverse_iterator<iterator>;
                using const_reverse_iterator = std::reverse_iterator<const_iterator>;
                using difference_type = std::ptrdiff_t;
                using size_type = std::size_t;

                /// @brief Is the type of `get_multi_ptr`.
                template <access::decorated IsDecorated>
                using accessor_ptr = local_ptr<Element, IsDecorated>;

                /// @brief Holds no element.
                local_accessor() noexcept
                    : extent_(SushiSYCL::Api::uniform_range<K_STORED_DIMENSIONS>(0))
                {
                }

                /// @brief Takes one element of @p group, which a handler converts to.
                template <int Count = Dimensions, std::enable_if_t<Count == 0, int> = 0>
                explicit local_accessor(SushiSYCL::Api::LocalMemoryPlan& group,
                                        const property_list& /*properties*/ = {})
                    : extent_(SushiSYCL::Api::uniform_range<K_STORED_DIMENSIONS>(0)),
                      offset_(group.reserve(sizeof(Element), alignof(Element)))
                {
                    extent_[0] = 1;
                }

                /// @brief Takes @p extent elements of @p group, which a handler converts to.
                /// @pre There is a dimension.
                local_accessor(range<K_STORED_DIMENSIONS> extent,
                               SushiSYCL::Api::LocalMemoryPlan& group,
                               const property_list& /*properties*/ = {})
                    : extent_(extent),
                      offset_(group.reserve(extent.size() * sizeof(Element), alignof(Element)))
                {
                    static_assert(Dimensions > 0, "An accessor without dimensions has no extent.");
                }

                /// @brief Stands for the memory of @p other and only reads it.
                template <typename Other,
                          std::enable_if_t<std::is_same_v<const Other, Element> &&
                                               !std::is_same_v<Other, Element>,
                                           int> = 0>
                local_accessor(const local_accessor<Other, Dimensions>& other) noexcept
                    : extent_(other.extent_), offset_(other.offset_)
                {
                }

                /// @brief Exchanges what this and @p other stand for.
                void swap(local_accessor& other) noexcept
                {
                    std::swap(*this, other);
                }

                /// @brief Returns how many bytes there are.
                [[nodiscard]] std::size_t byte_size() const noexcept
                {
                    return size() * sizeof(Element);
                }

                /// @brief Returns how many elements there are.
                [[nodiscard]] std::size_t size() const noexcept
                {
                    return extent_.size();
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
                [[nodiscard]] range<Count> get_range() const noexcept
                {
                    return extent_;
                }

                /// @brief Returns the one element.
                template <int Count = Dimensions, std::enable_if_t<Count == 0, int> = 0>
                operator Element&() const noexcept
                {
                    return *data();
                }

                /// @brief Writes @p value to the one element.
                template <int Count = Dimensions, std::enable_if_t<Count == 0, int> = 0>
                const local_accessor& operator=(const Element& value) const
                {
                    *data() = value;
                    return *this;
                }

                /// @brief Returns the element at @p index.
                /// @pre There is a dimension.
                [[nodiscard]] Element& operator[](id<K_STORED_DIMENSIONS> index) const noexcept
                {
                    static_assert(Dimensions > 0, "An accessor without dimensions has no index.");
                    return data()[SushiSYCL::Api::linear_index(index, extent_)];
                }

                /// @brief Returns what remains once the slowest dimension has the index @p index.
                template <int Count = Dimensions, std::enable_if_t<(Count > 1), int> = 0>
                [[nodiscard]] SushiSYCL::Api::ElementSlice<Element, Count - 1>
                operator[](std::size_t index) const noexcept
                {
                    std::size_t counts[Count] = {};
                    for (int dimension = 0; dimension < Count; ++dimension)
                    {
                        counts[dimension] = extent_[dimension];
                    }
                    return SushiSYCL::Api::ElementSlice<Element, Count>(data(),
                                                                        counts)[index];
                }

                /// @brief Returns a pointer to the first element.
                [[nodiscard]] local_ptr<Element> get_pointer() const noexcept
                {
                    return local_ptr<Element>(data());
                }

                /// @brief Returns a pointer to the first element.
                template <access::decorated IsDecorated>
                [[nodiscard]] accessor_ptr<IsDecorated> get_multi_ptr() const noexcept
                {
                    return accessor_ptr<IsDecorated>(data());
                }

                /// @brief Returns the address of the first element.
                [[nodiscard]] iterator begin() const noexcept
                {
                    return data();
                }

                /// @brief Returns the address behind the last element.
                [[nodiscard]] iterator end() const noexcept
                {
                    return data() + size();
                }

                /// @brief Returns the address of the first element.
                [[nodiscard]] const_iterator cbegin() const noexcept
                {
                    return begin();
                }

                /// @brief Returns the address behind the last element.
                [[nodiscard]] const_iterator cend() const noexcept
                {
                    return end();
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

                friend bool operator==(const local_accessor& left,
                                       const local_accessor& right) noexcept
                {
                    return left.extent_ == right.extent_ && left.offset_ == right.offset_;
                }

                friend bool operator!=(const local_accessor& left,
                                       const local_accessor& right) noexcept
                {
                    return !(left == right);
                }

            private:
                template <typename, int>
                friend class local_accessor;
                friend struct std::hash<local_accessor>;

                /// @brief Returns the address of the first element.
                [[nodiscard]] Element* data() const noexcept
                {
                    return reinterpret_cast<Element*>(
                        static_cast<std::byte*>(SushiSYCL::CurrentTarget::dynamic_local_base()) +
                        offset_);
                }

                Extent extent_;
                std::size_t offset_ = 0;
        };
    } // namespace sushisycl_v0
} // namespace sycl

/// @brief Hashes a local accessor, so that copies of it have the same hash.
template <typename Element, int Dimensions>
struct std::hash<sycl::local_accessor<Element, Dimensions>>
{
        std::size_t
        operator()(const sycl::local_accessor<Element, Dimensions>& accessor) const noexcept
        {
            return std::hash<std::size_t>()(accessor.offset_);
        }
};
