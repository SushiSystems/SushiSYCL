/**************************************************************************/
/* float_features.hpp                                                     */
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
 * @file float_features.hpp
 * @brief Declares what a device tells about its arithmetic, and the keys of those questions.
 * @author Mustafa Garip
 * @see modules/runtime/device_info/README.md
 */

#pragma once

#include <cstdint>
#include <vector>

#include <SushiSYCL/device_info/device_query.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Names one property of the arithmetic of a type, with the number of the enumerator of
    /// `sycl::info::fp_config` that says the same.
    enum class FloatFeature : std::uint64_t
    {
        Denormals,            /**< Numbers below the least normal one are kept. */
        InfinityAndNaN,       /**< Infinities and NaNs exist. */
        RoundToNearest,       /**< Rounds to the nearest number, a tie to the even one. */
        RoundToZero,          /**< Can round towards zero. */
        RoundToInfinity,      /**< Can round towards either infinity. */
        FusedMultiplyAdd,     /**< Multiplies and adds with one rounding. */
        RoundedDivideAndRoot, /**< Rounds quotients and square roots correctly. */
        InSoftware,           /**< Adds and multiplies without an instruction for it. */
    };

    /// @brief Asks for the features of `half`, as numbers of `FloatFeature`; none without `fp16`.
    inline constexpr DeviceQuery<std::vector<std::uint64_t>> K_HALF_FEATURES{"half_fp_config"};

    /// @brief Asks for the features of `float`, as numbers of `FloatFeature`.
    inline constexpr DeviceQuery<std::vector<std::uint64_t>> K_SINGLE_FEATURES{"single_fp_config"};

    /// @brief Asks for the features of `double`, as numbers of `FloatFeature`; none without `fp64`.
    inline constexpr DeviceQuery<std::vector<std::uint64_t>> K_DOUBLE_FEATURES{"double_fp_config"};

    /// @brief Returns the features `double` has to have in SYCL, which are those of IEEE 754 but for
    /// the rounding of quotients: SYCL asks for that of `float` alone.
    [[nodiscard]] inline std::vector<std::uint64_t> ieee_double_features()
    {
        return {static_cast<std::uint64_t>(FloatFeature::Denormals),
                static_cast<std::uint64_t>(FloatFeature::InfinityAndNaN),
                static_cast<std::uint64_t>(FloatFeature::RoundToNearest),
                static_cast<std::uint64_t>(FloatFeature::RoundToZero),
                static_cast<std::uint64_t>(FloatFeature::RoundToInfinity),
                static_cast<std::uint64_t>(FloatFeature::FusedMultiplyAdd)};
    }

    /// @brief Returns the features of a `float` that follows IEEE 754 in everything.
    [[nodiscard]] inline std::vector<std::uint64_t> ieee_single_features()
    {
        std::vector<std::uint64_t> features = ieee_double_features();
        features.push_back(static_cast<std::uint64_t>(FloatFeature::RoundedDivideAndRoot));
        return features;
    }
} // namespace SushiSYCL::Runtime
