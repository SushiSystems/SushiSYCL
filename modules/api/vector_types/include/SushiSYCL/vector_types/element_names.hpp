/**************************************************************************/
/* element_names.hpp                                                      */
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
 * @file element_names.hpp
 * @brief Declares the functions that name an element of a vector.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

namespace SushiSYCL::Api
{
/// @brief Declares @p name, which returns a reference to the element at the place @p index.
#define SUSHISYCL_ELEMENT_NAME(name, index)                                                        \
    [[nodiscard]] constexpr decltype(auto) name() noexcept                                         \
    {                                                                                              \
        return static_cast<Derived&>(*this)[index];                                                \
    }                                                                                              \
    [[nodiscard]] constexpr decltype(auto) name() const noexcept                                   \
    {                                                                                              \
        return static_cast<const Derived&>(*this)[index];                                          \
    }

    /**
     * @brief Gives a vector or a view the functions `s0`, `x`, `r` and their like.
     *
     * @tparam Derived The vector or view, which inherits this class and has `operator[]`.
     * @tparam Next The class this one adds to.
     */
    template <typename Derived, int Count, typename Next>
    class ElementNames;

    /// @brief Names 1 element.
    template <typename Derived, typename Next>
    class ElementNames<Derived, 1, Next> : public Next
    {
        public:
            SUSHISYCL_ELEMENT_NAME(s0, 0)
            SUSHISYCL_ELEMENT_NAME(x, 0)
    };

    /// @brief Names 2 elements.
    template <typename Derived, typename Next>
    class ElementNames<Derived, 2, Next> : public Next
    {
        public:
            SUSHISYCL_ELEMENT_NAME(s0, 0)
            SUSHISYCL_ELEMENT_NAME(s1, 1)
            SUSHISYCL_ELEMENT_NAME(x, 0)
            SUSHISYCL_ELEMENT_NAME(y, 1)
    };

    /// @brief Names 3 elements.
    template <typename Derived, typename Next>
    class ElementNames<Derived, 3, Next> : public Next
    {
        public:
            SUSHISYCL_ELEMENT_NAME(s0, 0)
            SUSHISYCL_ELEMENT_NAME(s1, 1)
            SUSHISYCL_ELEMENT_NAME(s2, 2)
            SUSHISYCL_ELEMENT_NAME(x, 0)
            SUSHISYCL_ELEMENT_NAME(y, 1)
            SUSHISYCL_ELEMENT_NAME(z, 2)
    };

    /// @brief Names 4 elements.
    template <typename Derived, typename Next>
    class ElementNames<Derived, 4, Next> : public Next
    {
        public:
            SUSHISYCL_ELEMENT_NAME(s0, 0)
            SUSHISYCL_ELEMENT_NAME(s1, 1)
            SUSHISYCL_ELEMENT_NAME(s2, 2)
            SUSHISYCL_ELEMENT_NAME(s3, 3)
            SUSHISYCL_ELEMENT_NAME(x, 0)
            SUSHISYCL_ELEMENT_NAME(y, 1)
            SUSHISYCL_ELEMENT_NAME(z, 2)
            SUSHISYCL_ELEMENT_NAME(w, 3)
            SUSHISYCL_ELEMENT_NAME(r, 0)
            SUSHISYCL_ELEMENT_NAME(g, 1)
            SUSHISYCL_ELEMENT_NAME(b, 2)
            SUSHISYCL_ELEMENT_NAME(a, 3)
    };

    /// @brief Names 8 elements.
    template <typename Derived, typename Next>
    class ElementNames<Derived, 8, Next> : public Next
    {
        public:
            SUSHISYCL_ELEMENT_NAME(s0, 0)
            SUSHISYCL_ELEMENT_NAME(s1, 1)
            SUSHISYCL_ELEMENT_NAME(s2, 2)
            SUSHISYCL_ELEMENT_NAME(s3, 3)
            SUSHISYCL_ELEMENT_NAME(s4, 4)
            SUSHISYCL_ELEMENT_NAME(s5, 5)
            SUSHISYCL_ELEMENT_NAME(s6, 6)
            SUSHISYCL_ELEMENT_NAME(s7, 7)
    };

    /// @brief Names 16 elements.
    template <typename Derived, typename Next>
    class ElementNames<Derived, 16, Next> : public Next
    {
        public:
            SUSHISYCL_ELEMENT_NAME(s0, 0)
            SUSHISYCL_ELEMENT_NAME(s1, 1)
            SUSHISYCL_ELEMENT_NAME(s2, 2)
            SUSHISYCL_ELEMENT_NAME(s3, 3)
            SUSHISYCL_ELEMENT_NAME(s4, 4)
            SUSHISYCL_ELEMENT_NAME(s5, 5)
            SUSHISYCL_ELEMENT_NAME(s6, 6)
            SUSHISYCL_ELEMENT_NAME(s7, 7)
            SUSHISYCL_ELEMENT_NAME(s8, 8)
            SUSHISYCL_ELEMENT_NAME(s9, 9)
            SUSHISYCL_ELEMENT_NAME(sA, 10)
            SUSHISYCL_ELEMENT_NAME(sB, 11)
            SUSHISYCL_ELEMENT_NAME(sC, 12)
            SUSHISYCL_ELEMENT_NAME(sD, 13)
            SUSHISYCL_ELEMENT_NAME(sE, 14)
            SUSHISYCL_ELEMENT_NAME(sF, 15)
    };

#undef SUSHISYCL_ELEMENT_NAME
} // namespace SushiSYCL::Api
