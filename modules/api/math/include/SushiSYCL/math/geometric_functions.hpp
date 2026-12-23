/**************************************************************************/
/* geometric_functions.hpp                                                */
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
 * @file geometric_functions.hpp
 * @brief Declares the functions of vectors in space.
 * @author Mustafa Garip
 * @see modules/api/math/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/device_math/target_functions.hpp>
#include <SushiSYCL/math/apply_to_operands.hpp>
#include <SushiSYCL/math/operand_values.hpp>
#include <SushiSYCL/math/vector_length.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Returns the vector product of the first three numbers; a fourth becomes 0.
        template <typename Geo3or4Float1, typename Geo3or4Float2,
                  typename Result = SushiSYCL::Api::FloatGroup<Geo3or4Float1, Geo3or4Float2>,
                  std::enable_if_t<SushiSYCL::Api::count_numbers<Result>() == 3 ||
                                       SushiSYCL::Api::count_numbers<Result>() == 4,
                                   int> = 0>
        [[nodiscard]] Result cross(const Geo3or4Float1& p0, const Geo3or4Float2& p1) noexcept
        {
            using SushiSYCL::DeviceMath::widened;
            using Number = SushiSYCL::Api::NumberOf<Result>;
            Result result{};
            for (int index = 0; index < 3; ++index)
            {
                const int next = (index + 1) % 3;
                const int last = (index + 2) % 3;
                result[index] = static_cast<Number>(widened(p0[next]) * widened(p1[last]) -
                                                    widened(p0[last]) * widened(p1[next]));
            }
            return result;
        }

        /// @brief Returns the sum of the products of the numbers at each place.
        template <typename GeoFloat1, typename GeoFloat2,
                  typename = SushiSYCL::Api::GeometricValues<GeoFloat1, GeoFloat2>>
        [[nodiscard]] SushiSYCL::Api::NumberOf<GeoFloat1> dot(const GeoFloat1& p0,
                                                              const GeoFloat2& p1) noexcept
        {
            using SushiSYCL::Api::places_of;
            using SushiSYCL::DeviceMath::widened;
            using Number = SushiSYCL::Api::NumberOf<GeoFloat1>;
            using Wide = SushiSYCL::DeviceMath::WideOf<Number>;
            return static_cast<Number>(
                SushiSYCL::Api::sum_terms<Wide, SushiSYCL::Api::count_numbers<GeoFloat1>()>(
                    [&](int index)
                    {
                        return widened(places_of(p0)[index]) * widened(places_of(p1)[index]);
                    }));
        }

        /// @brief Returns the length of @p p, also when the squares of its numbers do not fit.
        template <typename GeoFloat, typename = SushiSYCL::Api::GeometricValues<GeoFloat>>
        [[nodiscard]] SushiSYCL::Api::NumberOf<GeoFloat> length(const GeoFloat& p) noexcept
        {
            return SushiSYCL::Api::VectorLength<GeoFloat>(p).value();
        }

        /// @brief Returns the length of the difference of @p p0 and @p p1.
        template <typename GeoFloat1, typename GeoFloat2,
                  typename Values = SushiSYCL::Api::GeometricValues<GeoFloat1, GeoFloat2>>
        [[nodiscard]] SushiSYCL::Api::NumberOf<GeoFloat1> distance(const GeoFloat1& p0,
                                                                   const GeoFloat2& p1) noexcept
        {
            return length(static_cast<Values>(p0 - p1));
        }

        /// @brief Returns the vector of length 1 in the direction of @p p, or @p p if it is 0.
        template <typename GeoFloat, typename Result = SushiSYCL::Api::GeometricValues<GeoFloat>>
        [[nodiscard]] Result normalize(const GeoFloat& p) noexcept
        {
            return SushiSYCL::Api::VectorLength<GeoFloat>(p).direction();
        }

        /// @brief Returns the length of @p p.
        /// @pre The squares of its numbers are normal numbers.
        template <
            typename FloatGeo, typename = SushiSYCL::Api::GeometricValues<FloatGeo>,
            std::enable_if_t<std::is_same_v<SushiSYCL::Api::NumberOf<FloatGeo>, float>, int> = 0>
        [[nodiscard]] float fast_length(const FloatGeo& p) noexcept
        {
            return SushiSYCL::DeviceMath::Sqrt{}(dot(p, p));
        }

        /// @brief Returns the length of the difference of @p p0 and @p p1.
        /// @pre The squares of the differences are normal numbers.
        template <
            typename FloatGeo1, typename FloatGeo2,
            typename Values = SushiSYCL::Api::GeometricValues<FloatGeo1, FloatGeo2>,
            std::enable_if_t<std::is_same_v<SushiSYCL::Api::NumberOf<Values>, float>, int> = 0>
        [[nodiscard]] float fast_distance(const FloatGeo1& p0, const FloatGeo2& p1) noexcept
        {
            return fast_length(static_cast<Values>(p0 - p1));
        }

        /// @brief Returns the vector of length 1 in the direction of @p p, or @p p if it is 0.
        /// @pre The squares of its numbers are normal numbers or 0.
        template <
            typename FloatGeo, typename Result = SushiSYCL::Api::GeometricValues<FloatGeo>,
            std::enable_if_t<std::is_same_v<SushiSYCL::Api::NumberOf<Result>, float>, int> = 0>
        [[nodiscard]] Result fast_normalize(const FloatGeo& p) noexcept
        {
            const float squares = dot(p, p);
            return p * (squares == 0.0F ? 1.0F : SushiSYCL::DeviceMath::Rsqrt{}(squares));
        }
    } // namespace sushisycl_v0
} // namespace sycl
