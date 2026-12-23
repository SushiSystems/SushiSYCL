/**************************************************************************/
/* vector_members.hpp                                                     */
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
 * @file vector_members.hpp
 * @brief Declares what a vector and a view of one tell and make of their elements.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/atomics/address_space.hpp>
#include <SushiSYCL/memory_spaces/decorated.hpp>
#include <SushiSYCL/memory_spaces/multi_ptr_declaration.hpp>
#include <SushiSYCL/vector_types/bit_cast.hpp>
#include <SushiSYCL/vector_types/convert_number.hpp>
#include <SushiSYCL/vector_types/each_element.hpp>
#include <SushiSYCL/vector_types/element_traits.hpp>
#include <SushiSYCL/vector_types/rounding_mode.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Gives a vector or a view its size, its conversions and `store()`.
     *
     * @tparam Derived The vector or view, which inherits this class and has `operator[]`.
     * @tparam Next The class this one adds to.
     */
    template <typename Derived, typename DataT, int Count, typename Next>
    class VectorMembers : public Next
    {
        public:
            using element_type = DataT;
            using value_type = DataT;

            /// @brief Returns the number of elements.
            [[nodiscard]] static constexpr std::size_t size() noexcept
            {
                return Count;
            }

            /// @brief Returns the bytes of a vector of so many elements; three take those of four.
            [[nodiscard]] static constexpr std::size_t byte_size() noexcept
            {
                return sizeof(sycl::vec<DataT, Count>);
            }

            /// @brief Returns what `size()` does.
            [[nodiscard]] [[deprecated("use size()")]] constexpr std::size_t
            get_count() const noexcept
            {
                return size();
            }

            /// @brief Returns what `byte_size()` does.
            [[nodiscard]] [[deprecated("use byte_size()")]] constexpr std::size_t
            get_size() const noexcept
            {
                return byte_size();
            }

            /// @brief Returns the elements converted to @p ConvertT.
            /// @tparam RoundingMode Says how a number that @p ConvertT does not hold is rounded.
            /// @pre The rounded numbers are within the range of an integer @p ConvertT.
            template <typename ConvertT,
                      sycl::rounding_mode RoundingMode = sycl::rounding_mode::automatic>
            [[nodiscard]] constexpr sycl::vec<ConvertT, Count> convert() const noexcept
            {
                return each_element<sycl::vec<ConvertT, Count>>(
                    [](DataT element)
                    {
                        return convert_number<ConvertT, RoundingMode>(element);
                    },
                    derived());
            }

            /// @brief Returns the object of type @p AsT that has the bytes of the vector.
            template <typename AsT>
            [[nodiscard]] constexpr AsT as() const noexcept
            {
                return sycl::bit_cast<AsT>(static_cast<sycl::vec<DataT, Count>>(derived()));
            }

            /// @brief Writes the elements to @p pointer, past @p offset times as many.
            constexpr void store(std::size_t offset, DataT* pointer) const noexcept
            {
                for (int index = 0; index < Count; ++index)
                {
                    pointer[offset * Count + static_cast<std::size_t>(index)] = derived()[index];
                }
            }

            /// @brief Writes the elements to @p pointer, past @p offset times as many.
            template <sycl::access::address_space AddressSpace, sycl::access::decorated IsDecorated>
            constexpr void
            store(std::size_t offset,
                  sycl::multi_ptr<DataT, AddressSpace, IsDecorated> pointer) const noexcept
            {
                store(offset, pointer.get_raw());
            }

        private:
            /// @brief Returns the vector or view.
            [[nodiscard]] constexpr const Derived& derived() const noexcept
            {
                return static_cast<const Derived&>(*this);
            }
    };
} // namespace SushiSYCL::Api
