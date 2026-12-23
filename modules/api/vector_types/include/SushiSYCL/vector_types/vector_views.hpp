/**************************************************************************/
/* vector_views.hpp                                                       */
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
 * @file vector_views.hpp
 * @brief Declares the functions that return a view of some elements of a vector.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/vector_types/element_traits.hpp>

namespace SushiSYCL::Api
{
    /// @brief Says where the elements of a vector or of a view of one are.
    template <typename Shown>
    struct ViewSource;

    /// @brief Is the case of a vector.
    template <typename DataT, int NumElements>
    struct ViewSource<sycl::vec<DataT, NumElements>>
    {
            /// @brief Returns the first element.
            template <typename Vector>
            [[nodiscard]] static constexpr auto* first(Vector& vector) noexcept
            {
                return &vector[0];
            }

            /// @brief Returns the place in the vector of the element at @p position.
            [[nodiscard]] static constexpr int place(int position) noexcept
            {
                return position;
            }
    };

    /// @brief Is the case of a view.
    template <typename Element, int... Indexes>
    struct ViewSource<Swizzle<Element, Indexes...>>
    {
            /// @brief Returns the first element of the vector the view shows.
            [[nodiscard]] static constexpr Element*
            first(const Swizzle<Element, Indexes...>& view) noexcept
            {
                return view.first_;
            }

            /// @brief Returns the place in the vector of the element at @p position.
            ///
            /// A view of three elements shows its last one again as the fourth.
            [[nodiscard]] static constexpr int place(int position) noexcept
            {
                constexpr int K_PLACES[] = {Indexes...};
                constexpr int K_LAST = static_cast<int>(sizeof...(Indexes)) - 1;
                return K_PLACES[position < K_LAST ? position : K_LAST];
            }
    };

    /// @brief Carries numbers as a type.
    template <typename Integer, Integer... Numbers>
    struct NumberSequence
    {
    };

    /// @brief Names the sequence of the numbers from 0 to below @p Count.
    template <int Count>
    using NumbersBelow = __make_integer_seq<NumberSequence, int, Count>;

    /// @brief Says whether @p Count is a number of elements a vector can have.
    template <int Count>
    inline constexpr bool is_vector_size_v =
        (Count >= 1 && Count <= 4) || Count == 8 || Count == 16;

    /**
     * @brief Gives a vector or a view the views of its elements.
     *
     * @tparam Derived The vector or view, which inherits this class.
     * @tparam Next The class this one adds to.
     */
    template <typename Derived, int Count, typename Next>
    class VectorViews : public Next
    {
        public:
            /// @brief Returns the view of the elements at the places @p Positions.
            template <int... Positions,
                      std::enable_if_t<is_vector_size_v<sizeof...(Positions)> &&
                                           ((Positions >= 0 && Positions < Count) && ...),
                                       int> = 0>
            [[nodiscard]] constexpr auto swizzle() noexcept
            {
                return view<Positions...>(static_cast<Derived&>(*this));
            }

            /// @brief Returns the view of the elements at the places @p Positions.
            template <int... Positions,
                      std::enable_if_t<is_vector_size_v<sizeof...(Positions)> &&
                                           ((Positions >= 0 && Positions < Count) && ...),
                                       int> = 0>
            [[nodiscard]] constexpr auto swizzle() const noexcept
            {
                return view<Positions...>(static_cast<const Derived&>(*this));
            }

/// @brief Declares @p name, which returns every @p stride th element from the place @p start on.
#define SUSHISYCL_HALF_VIEW(name, start, stride)                                                   \
    template <int Size = Count, std::enable_if_t<(Size > 1), int> = 0>                             \
    [[nodiscard]] constexpr auto name() noexcept                                                   \
    {                                                                                              \
        return half<start, stride>(static_cast<Derived&>(*this), NumbersBelow<K_HALF>{});          \
    }                                                                                              \
    template <int Size = Count, std::enable_if_t<(Size > 1), int> = 0>                             \
    [[nodiscard]] constexpr auto name() const noexcept                                             \
    {                                                                                              \
        return half<start, stride>(static_cast<const Derived&>(*this), NumbersBelow<K_HALF>{});    \
    }

            SUSHISYCL_HALF_VIEW(lo, 0, 1)
            SUSHISYCL_HALF_VIEW(hi, K_HALF, 1)
            SUSHISYCL_HALF_VIEW(odd, 1, 2)
            SUSHISYCL_HALF_VIEW(even, 0, 2)

#undef SUSHISYCL_HALF_VIEW

        private:
            /// @brief Is half the elements; three count as four.
            static constexpr int K_HALF = (Count + 1) / 2;

            /// @brief Returns the view of the elements of @p shown at the places @p Positions.
            template <int... Positions, typename Shown>
            [[nodiscard]] static constexpr auto view(Shown& shown) noexcept
            {
                using Source = ViewSource<Derived>;
                using Element = std::remove_pointer_t<decltype(Source::first(shown))>;
                return Swizzle<Element, Source::place(Positions)...>(Source::first(shown));
            }

            /// @brief Returns the view of half the elements of @p shown.
            template <int Start, int Stride, typename Shown, int... Numbers>
            [[nodiscard]] static constexpr auto half(Shown& shown,
                                                     NumberSequence<int, Numbers...>) noexcept
            {
                return view<(Start + Stride * Numbers)...>(shown);
            }
    };
} // namespace SushiSYCL::Api
