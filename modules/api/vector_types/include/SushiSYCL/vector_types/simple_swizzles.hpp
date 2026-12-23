/**************************************************************************/
/* simple_swizzles.hpp                                                    */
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
 * @file simple_swizzles.hpp
 * @brief Declares the views of a vector that are named after their elements.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

namespace SushiSYCL::Api
{
    /// @brief Returns the place of the element that @p letter names.
    [[nodiscard]] constexpr int place_of_letter(char letter) noexcept
    {
        switch (letter)
        {
            case 'x':
            case 'r': return 0;
            case 'y':
            case 'g': return 1;
            case 'z':
            case 'b': return 2;
            default: return 3;
        }
    }

/// @brief Declares @p name, which returns the view of the elements at the places that follow.
#define SUSHISYCL_NAMED_VIEW(name, ...)                                                            \
    [[nodiscard]] constexpr decltype(auto) name() noexcept                                         \
    {                                                                                              \
        return static_cast<Derived&>(*this).template swizzle<__VA_ARGS__>();                       \
    }                                                                                              \
    [[nodiscard]] constexpr decltype(auto) name() const noexcept                                   \
    {                                                                                              \
        return static_cast<const Derived&>(*this).template swizzle<__VA_ARGS__>();                 \
    }

/// @brief Declares a view whose name has two, three or four letters.
#define SUSHISYCL_VIEW_OF_2(name)                                                                  \
    SUSHISYCL_NAMED_VIEW(name, place_of_letter(#name[0]), place_of_letter(#name[1]))
#define SUSHISYCL_VIEW_OF_3(name)                                                                  \
    SUSHISYCL_NAMED_VIEW(name, place_of_letter(#name[0]), place_of_letter(#name[1]),               \
                         place_of_letter(#name[2]))
#define SUSHISYCL_VIEW_OF_4(name)                                                                  \
    SUSHISYCL_NAMED_VIEW(name, place_of_letter(#name[0]), place_of_letter(#name[1]),               \
                         place_of_letter(#name[2]), place_of_letter(#name[3]))

/// @brief Calls @p use with every name of @p start and one more of two, three or four letters.
#define SUSHISYCL_1_OF_2(use, start, a, b) use(start##a) use(start##b)
#define SUSHISYCL_1_OF_3(use, start, a, b, c) use(start##a) use(start##b) use(start##c)
#define SUSHISYCL_1_OF_4(use, start, a, b, c, d)                                                   \
    use(start##a) use(start##b) use(start##c) use(start##d)

/// @brief Calls @p use with every name of @p start and two more letters.
#define SUSHISYCL_2_OF_2(use, start, a, b)                                                         \
    SUSHISYCL_1_OF_2(use, start##a, a, b) SUSHISYCL_1_OF_2(use, start##b, a, b)
#define SUSHISYCL_2_OF_3(use, start, a, b, c)                                                      \
    SUSHISYCL_1_OF_3(use, start##a, a, b, c)                                                       \
    SUSHISYCL_1_OF_3(use, start##b, a, b, c) SUSHISYCL_1_OF_3(use, start##c, a, b, c)
#define SUSHISYCL_2_OF_4(use, start, a, b, c, d)                                                   \
    SUSHISYCL_1_OF_4(use, start##a, a, b, c, d)                                                    \
    SUSHISYCL_1_OF_4(use, start##b, a, b, c, d)                                                    \
    SUSHISYCL_1_OF_4(use, start##c, a, b, c, d) SUSHISYCL_1_OF_4(use, start##d, a, b, c, d)

/// @brief Calls @p use with every name of @p start and three more letters.
#define SUSHISYCL_3_OF_2(use, start, a, b)                                                         \
    SUSHISYCL_2_OF_2(use, start##a, a, b) SUSHISYCL_2_OF_2(use, start##b, a, b)
#define SUSHISYCL_3_OF_3(use, start, a, b, c)                                                      \
    SUSHISYCL_2_OF_3(use, start##a, a, b, c)                                                       \
    SUSHISYCL_2_OF_3(use, start##b, a, b, c) SUSHISYCL_2_OF_3(use, start##c, a, b, c)
#define SUSHISYCL_3_OF_4(use, start, a, b, c, d)                                                   \
    SUSHISYCL_2_OF_4(use, start##a, a, b, c, d)                                                    \
    SUSHISYCL_2_OF_4(use, start##b, a, b, c, d)                                                    \
    SUSHISYCL_2_OF_4(use, start##c, a, b, c, d) SUSHISYCL_2_OF_4(use, start##d, a, b, c, d)

/// @brief Calls @p use with every name that starts with one letter and has three more.
#define SUSHISYCL_4_OF_2(use, a, b) SUSHISYCL_3_OF_2(use, a, a, b) SUSHISYCL_3_OF_2(use, b, a, b)
#define SUSHISYCL_4_OF_3(use, a, b, c)                                                             \
    SUSHISYCL_3_OF_3(use, a, a, b, c)                                                              \
    SUSHISYCL_3_OF_3(use, b, a, b, c) SUSHISYCL_3_OF_3(use, c, a, b, c)
#define SUSHISYCL_4_OF_4(use, a, b, c, d)                                                          \
    SUSHISYCL_3_OF_4(use, a, a, b, c, d)                                                           \
    SUSHISYCL_3_OF_4(use, b, a, b, c, d)                                                           \
    SUSHISYCL_3_OF_4(use, c, a, b, c, d) SUSHISYCL_3_OF_4(use, d, a, b, c, d)

/// @brief Declares every view of four elements that have the names @p a to @p d.
#define SUSHISYCL_VIEWS_OF_4_LETTERS(a, b, c, d)                                                   \
    SUSHISYCL_1_OF_4(SUSHISYCL_VIEW_OF_2, a, a, b, c, d)                                           \
    SUSHISYCL_1_OF_4(SUSHISYCL_VIEW_OF_2, b, a, b, c, d)                                           \
    SUSHISYCL_1_OF_4(SUSHISYCL_VIEW_OF_2, c, a, b, c, d)                                           \
    SUSHISYCL_1_OF_4(SUSHISYCL_VIEW_OF_2, d, a, b, c, d)                                           \
    SUSHISYCL_2_OF_4(SUSHISYCL_VIEW_OF_3, a, a, b, c, d)                                           \
    SUSHISYCL_2_OF_4(SUSHISYCL_VIEW_OF_3, b, a, b, c, d)                                           \
    SUSHISYCL_2_OF_4(SUSHISYCL_VIEW_OF_3, c, a, b, c, d)                                           \
    SUSHISYCL_2_OF_4(SUSHISYCL_VIEW_OF_3, d, a, b, c, d)                                           \
    SUSHISYCL_4_OF_4(SUSHISYCL_VIEW_OF_4, a, b, c, d)

    /**
     * @brief Adds nothing to a vector of one element or of more than four.
     *
     * @tparam Derived The vector or view, which inherits this class and has `swizzle()`.
     * @tparam Next The class this one adds to.
     */
    template <typename Derived, int Count, typename Next>
    class SimpleSwizzles : public Next
    {
    };

    /// @brief Names every view of two elements, from `xx()` to `yyyy()`.
    template <typename Derived, typename Next>
    class SimpleSwizzles<Derived, 2, Next> : public Next
    {
        public:
            SUSHISYCL_1_OF_2(SUSHISYCL_VIEW_OF_2, x, x, y)
            SUSHISYCL_1_OF_2(SUSHISYCL_VIEW_OF_2, y, x, y)
            SUSHISYCL_2_OF_2(SUSHISYCL_VIEW_OF_3, x, x, y)
            SUSHISYCL_2_OF_2(SUSHISYCL_VIEW_OF_3, y, x, y)
            SUSHISYCL_4_OF_2(SUSHISYCL_VIEW_OF_4, x, y)
    };

    /// @brief Names every view of three elements, from `xx()` to `zzzz()`.
    template <typename Derived, typename Next>
    class SimpleSwizzles<Derived, 3, Next> : public Next
    {
        public:
            SUSHISYCL_1_OF_3(SUSHISYCL_VIEW_OF_2, x, x, y, z)
            SUSHISYCL_1_OF_3(SUSHISYCL_VIEW_OF_2, y, x, y, z)
            SUSHISYCL_1_OF_3(SUSHISYCL_VIEW_OF_2, z, x, y, z)
            SUSHISYCL_2_OF_3(SUSHISYCL_VIEW_OF_3, x, x, y, z)
            SUSHISYCL_2_OF_3(SUSHISYCL_VIEW_OF_3, y, x, y, z)
            SUSHISYCL_2_OF_3(SUSHISYCL_VIEW_OF_3, z, x, y, z)
            SUSHISYCL_4_OF_3(SUSHISYCL_VIEW_OF_4, x, y, z)
    };

    /// @brief Names every view of four elements, from `xx()` to `wwww()` and `rr()` to `aaaa()`.
    template <typename Derived, typename Next>
    class SimpleSwizzles<Derived, 4, Next> : public Next
    {
        public:
            SUSHISYCL_VIEWS_OF_4_LETTERS(x, y, z, w)
            SUSHISYCL_VIEWS_OF_4_LETTERS(r, g, b, a)
    };

#undef SUSHISYCL_NAMED_VIEW
#undef SUSHISYCL_VIEW_OF_2
#undef SUSHISYCL_VIEW_OF_3
#undef SUSHISYCL_VIEW_OF_4
#undef SUSHISYCL_1_OF_2
#undef SUSHISYCL_1_OF_3
#undef SUSHISYCL_1_OF_4
#undef SUSHISYCL_2_OF_2
#undef SUSHISYCL_2_OF_3
#undef SUSHISYCL_2_OF_4
#undef SUSHISYCL_3_OF_2
#undef SUSHISYCL_3_OF_3
#undef SUSHISYCL_3_OF_4
#undef SUSHISYCL_4_OF_2
#undef SUSHISYCL_4_OF_3
#undef SUSHISYCL_4_OF_4
#undef SUSHISYCL_VIEWS_OF_4_LETTERS
} // namespace SushiSYCL::Api
