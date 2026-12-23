/**************************************************************************/
/* vec.hpp                                                                */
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
 * @file vec.hpp
 * @brief Declares the vector of a few elements.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/atomics/address_space.hpp>
#include <SushiSYCL/memory_spaces/decorated.hpp>
#include <SushiSYCL/memory_spaces/multi_ptr_declaration.hpp>
#include <SushiSYCL/vector_types/element_load.hpp>
#include <SushiSYCL/vector_types/group_parts.hpp>
#include <SushiSYCL/vector_types/swizzle.hpp>
#include <SushiSYCL/vector_types/vector_features.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Holds 1, 2, 3, 4, 8 or 16 elements, on which the operators act one by one.
         *
         * Three elements take the room of four. The vector is aligned to its size, to 64 bytes at
         * most.
         *
         * @tparam DataT An arithmetic type, `half` or `std::byte`.
         */
        template <typename DataT, int NumElements>
        class vec
            : public SushiSYCL::Api::VectorFeatures<vec<DataT, NumElements>, DataT, NumElements>
        {
                static_assert(SushiSYCL::Api::is_vector_size_v<NumElements>,
                              "a sycl::vec has 1, 2, 3, 4, 8 or 16 elements");

                static constexpr int K_STORED = NumElements == 3 ? 4 : NumElements;
                static constexpr std::size_t K_BYTES = sizeof(DataT) * K_STORED;

            public:
                /// @brief Leaves the elements without a value, as an array does.
                vec() = default;

                /// @brief Holds @p arg at every place.
                template <int Count = NumElements, std::enable_if_t<(Count > 1), int> = 0>
                explicit constexpr vec(const DataT& arg) noexcept : elements_{}
                {
                    for (int index = 0; index < NumElements; ++index)
                    {
                        elements_[index] = arg;
                    }
                }

                /// @brief Holds @p arg.
                template <int Count = NumElements, std::enable_if_t<Count == 1, int> = 0>
                constexpr vec(const DataT& arg) noexcept : elements_{arg}
                {
                }

                /// @brief Holds the values and the elements of the vectors @p args one after another.
                /// @tparam ArgTN Give together exactly the elements of this vector.
                template <typename... ArgTN,
                          std::enable_if_t<SushiSYCL::Api::are_parts_v<vec, ArgTN...>, int> = 0>
                constexpr vec(const ArgTN&... args) noexcept : elements_{}
                {
                    SushiSYCL::Api::fill_from_parts(*this, args...);
                }

                /// @brief Writes @p rhs to every place.
                template <typename T,
                          std::enable_if_t<std::is_convertible_v<const T&, DataT>, int> = 0>
                constexpr vec& operator=(const T& rhs) noexcept
                {
                    return *this = vec(static_cast<DataT>(rhs));
                }

                /// @brief Returns the element at the place @p index.
                [[nodiscard]] constexpr DataT& operator[](int index) noexcept
                {
                    return elements_[index];
                }

                /// @brief Returns the element at the place @p index.
                [[nodiscard]] constexpr const DataT& operator[](int index) const noexcept
                {
                    return elements_[index];
                }

                /// @brief Reads the elements from @p ptr, past @p offset times as many.
                constexpr void load(std::size_t offset, const DataT* ptr) noexcept
                {
                    SushiSYCL::Api::load_elements(*this, offset, ptr);
                }

                /// @brief Reads the elements from @p ptr, past @p offset times as many.
                template <access::address_space AddressSpace, access::decorated IsDecorated>
                constexpr void load(std::size_t offset,
                                    multi_ptr<const DataT, AddressSpace, IsDecorated> ptr) noexcept
                {
                    SushiSYCL::Api::load_elements(*this, offset, ptr.get_raw());
                }

            private:
                alignas(K_BYTES < 64 ? K_BYTES : 64) DataT elements_[K_STORED];
        };

        /// @brief Finds the vector of the values a program lists, which all have one type.
        template <typename T, typename... U,
                  typename = std::enable_if_t<(std::is_same_v<T, U> && ...)>>
        vec(T, U...) -> vec<T, sizeof...(U) + 1>;
    } // namespace sushisycl_v0
} // namespace sycl
