/**************************************************************************/
/* index_vector.hpp                                                       */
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
 * @file index_vector.hpp
 * @brief Declares the numbers per dimension that `range` and `id` share, with their operators.
 * @author Mustafa Garip
 * @see modules/api/index_space/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

/// @brief Defines an operator that works dimension by dimension and returns a new object.
#define SUSHISYCL_INDEX_OPERATOR(op)                                                               \
    friend constexpr Derived operator op(const Derived& left, const Derived& right) noexcept       \
    {                                                                                              \
        Derived result = left;                                                                     \
        for (int dimension = 0; dimension < Dimensions; ++dimension)                               \
        {                                                                                          \
            result[dimension] = static_cast<std::size_t>(left[dimension] op right[dimension]);     \
        }                                                                                          \
        return result;                                                                             \
    }                                                                                              \
    template <typename Integer, std::enable_if_t<std::is_integral_v<Integer>, int> = 0>            \
    friend constexpr Derived operator op(const Derived& left, Integer right) noexcept              \
    {                                                                                              \
        return left op filled(left, static_cast<std::size_t>(right));                              \
    }                                                                                              \
    template <typename Integer, std::enable_if_t<std::is_integral_v<Integer>, int> = 0>            \
    friend constexpr Derived operator op(Integer left, const Derived& right) noexcept              \
    {                                                                                              \
        return filled(right, static_cast<std::size_t>(left)) op right;                             \
    }

/// @brief Defines an operator that works dimension by dimension and changes its left side.
#define SUSHISYCL_INDEX_ASSIGNMENT(op)                                                             \
    friend constexpr Derived& operator op##=(Derived & left, const Derived & right) noexcept       \
    {                                                                                              \
        return left = left op right;                                                               \
    }                                                                                              \
    friend constexpr Derived& operator op##=(Derived & left, std::size_t right) noexcept           \
    {                                                                                              \
        return left = left op right;                                                               \
    }

namespace SushiSYCL::Api
{
    /// @brief Lets a vector convert to nothing.
    struct NoConversion
    {
    };

    /**
     * @brief Holds one number per dimension; the last dimension varies fastest.
     *
     * @tparam Derived The class that inherits this one, which is copyable.
     * @tparam Dimensions 1, 2 or 3.
     * @tparam Conversion An empty base, which says what a vector converts to.
     */
    template <typename Derived, int Dimensions, typename Conversion>
    class IndexVector : public Conversion
    {
            static_assert(Dimensions >= 1 && Dimensions <= 3,
                          "An index space has 1, 2 or 3 dimensions.");

        public:
            /// @brief Returns the number in dimension @p dimension.
            [[nodiscard]] constexpr std::size_t get(int dimension) const noexcept
            {
                return values_[dimension];
            }

            /// @brief Returns the number in dimension @p dimension.
            [[nodiscard]] constexpr std::size_t& operator[](int dimension) noexcept
            {
                return values_[dimension];
            }

            /// @brief Returns the number in dimension @p dimension.
            [[nodiscard]] constexpr std::size_t operator[](int dimension) const noexcept
            {
                return values_[dimension];
            }

            friend constexpr bool operator==(const Derived& left, const Derived& right) noexcept
            {
                bool is_equal = true;
                for (int dimension = 0; dimension < Dimensions; ++dimension)
                {
                    is_equal = is_equal && left[dimension] == right[dimension];
                }
                return is_equal;
            }

            friend constexpr bool operator!=(const Derived& left, const Derived& right) noexcept
            {
                return !(left == right);
            }

            SUSHISYCL_INDEX_OPERATOR(+)
            SUSHISYCL_INDEX_OPERATOR(-)
            SUSHISYCL_INDEX_OPERATOR(*)
            SUSHISYCL_INDEX_OPERATOR(/)
            SUSHISYCL_INDEX_OPERATOR(%)
            SUSHISYCL_INDEX_OPERATOR(<<)
            SUSHISYCL_INDEX_OPERATOR(>>)
            SUSHISYCL_INDEX_OPERATOR(&)
            SUSHISYCL_INDEX_OPERATOR(|)
            SUSHISYCL_INDEX_OPERATOR(^)
            SUSHISYCL_INDEX_OPERATOR(&&)
            SUSHISYCL_INDEX_OPERATOR(||)
            SUSHISYCL_INDEX_OPERATOR(<)
            SUSHISYCL_INDEX_OPERATOR(>)
            SUSHISYCL_INDEX_OPERATOR(<=)
            SUSHISYCL_INDEX_OPERATOR(>=)

            SUSHISYCL_INDEX_ASSIGNMENT(+)
            SUSHISYCL_INDEX_ASSIGNMENT(-)
            SUSHISYCL_INDEX_ASSIGNMENT(*)
            SUSHISYCL_INDEX_ASSIGNMENT(/)
            SUSHISYCL_INDEX_ASSIGNMENT(%)
            SUSHISYCL_INDEX_ASSIGNMENT(<<)
            SUSHISYCL_INDEX_ASSIGNMENT(>>)
            SUSHISYCL_INDEX_ASSIGNMENT(&)
            SUSHISYCL_INDEX_ASSIGNMENT(|)
            SUSHISYCL_INDEX_ASSIGNMENT(^)

            friend constexpr Derived operator+(const Derived& operand) noexcept
            {
                return operand;
            }

            friend constexpr Derived operator-(const Derived& operand) noexcept
            {
                return std::size_t{0} - operand;
            }

            friend constexpr Derived& operator++(Derived& operand) noexcept
            {
                return operand += std::size_t{1};
            }

            friend constexpr Derived& operator--(Derived& operand) noexcept
            {
                return operand -= std::size_t{1};
            }

            friend constexpr Derived operator++(Derived& operand, int) noexcept
            {
                const Derived before = operand;
                ++operand;
                return before;
            }

            friend constexpr Derived operator--(Derived& operand, int) noexcept
            {
                const Derived before = operand;
                --operand;
                return before;
            }

        protected:
            /// @brief Holds @p first, @p second and @p third as far as there are dimensions.
            constexpr explicit IndexVector(std::size_t first, std::size_t second = 0,
                                           std::size_t third = 0) noexcept
                : values_{}
            {
                const std::size_t given[3] = {first, second, third};
                for (int dimension = 0; dimension < Dimensions; ++dimension)
                {
                    values_[dimension] = given[dimension];
                }
            }

        private:
            /// @brief Returns a copy of @p like that holds @p value in each dimension.
            static constexpr Derived filled(Derived like, std::size_t value) noexcept
            {
                for (int dimension = 0; dimension < Dimensions; ++dimension)
                {
                    like[dimension] = value;
                }
                return like;
            }

            std::size_t values_[Dimensions];
    };
} // namespace SushiSYCL::Api

#undef SUSHISYCL_INDEX_OPERATOR
#undef SUSHISYCL_INDEX_ASSIGNMENT
