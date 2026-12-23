/**************************************************************************/
/* swizzle.hpp                                                            */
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
 * @file swizzle.hpp
 * @brief Declares the view of some elements of a vector.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/atomics/address_space.hpp>
#include <SushiSYCL/memory_spaces/decorated.hpp>
#include <SushiSYCL/memory_spaces/multi_ptr_declaration.hpp>
#include <SushiSYCL/vector_types/each_element.hpp>
#include <SushiSYCL/vector_types/element_load.hpp>
#include <SushiSYCL/vector_types/element_traits.hpp>
#include <SushiSYCL/vector_types/vector_features.hpp>
#include <SushiSYCL/vector_types/vector_views.hpp>

namespace SushiSYCL::Api
{
    /// @brief Stands for @p Type in the signature of a function that a view does not offer.
    template <typename Type>
    struct Unavailable
    {
    };

    /**
     * @brief Shows the elements of a vector at the places @p Indexes as a vector of their own.
     *
     * What reads the view reads the vector, and an assignment writes to it. A program uses the view
     * where it is made: nobody copies it, and the vector outlives it.
     *
     * @tparam Element The type of the elements, const for a view that only reads.
     */
    template <typename Element, int... Indexes>
    class Swizzle final : public VectorFeatures<Swizzle<Element, Indexes...>,
                                                std::remove_const_t<Element>, sizeof...(Indexes)>
    {
            using DataT = std::remove_const_t<Element>;
            using Values = sycl::vec<DataT, sizeof...(Indexes)>;

            /// @brief Names @p Type in a view that can be written to, else a type nobody has.
            template <typename Type>
            using IfWritable =
                std::conditional_t<is_writable_view_v<Swizzle>, Type, Unavailable<Type>>;

        public:
            Swizzle() = delete;
            Swizzle(const Swizzle&) = delete;

            /// @brief Returns the elements the view shows.
            [[nodiscard]] constexpr operator Values() const noexcept
            {
                return each_element<Values>(
                    [](DataT element)
                    {
                        return element;
                    },
                    *this);
            }

            /// @brief Returns the element at the place @p index of the view.
            [[nodiscard]] constexpr Element& operator[](int index) const noexcept
            {
                constexpr int K_PLACES[] = {Indexes...};
                return first_[K_PLACES[index]];
            }

            /// @brief Writes the elements @p other shows, all read before the first is written.
            constexpr const Swizzle& operator=(IfWritable<const Swizzle&> other) const noexcept
            {
                return *this = static_cast<Values>(other);
            }

            /// @brief Writes the elements of @p values.
            constexpr const Swizzle& operator=(IfWritable<const Values&> values) const noexcept
            {
                load_elements(*this, 0, &values[0]);
                return *this;
            }

            /// @brief Writes the elements another view shows, or one value to every place.
            template <typename Operand,
                      std::enable_if_t<is_writable_view_v<Swizzle> && is_operand_v<Values, Operand>,
                                       int> = 0>
            constexpr const Swizzle& operator=(const Operand& operand) const noexcept
            {
                return *this = each_element<Values>(
                           [](const DataT& element)
                           {
                               return element;
                           },
                           elements_like<Values>(operand));
            }

            /// @brief Reads the elements from @p pointer, past @p offset times as many.
            constexpr void load(std::size_t offset, IfWritable<const DataT*> pointer) const noexcept
            {
                load_elements(*this, offset, pointer);
            }

            /// @brief Reads the elements from @p pointer, past @p offset times as many.
            template <sycl::access::address_space AddressSpace, sycl::access::decorated IsDecorated,
                      typename View = Swizzle, std::enable_if_t<is_writable_view_v<View>, int> = 0>
            constexpr void
            load(std::size_t offset,
                 sycl::multi_ptr<const DataT, AddressSpace, IsDecorated> pointer) const noexcept
            {
                load_elements(*this, offset, pointer.get_raw());
            }

        private:
            template <typename Derived, int Count, typename Next>
            friend class VectorViews;
            friend struct ViewSource<Swizzle>;

            /// @brief Shows elements of the vector whose first element is @p first.
            explicit constexpr Swizzle(Element* first) noexcept : first_(first)
            {
            }

            Element* const first_;
    };
} // namespace SushiSYCL::Api
