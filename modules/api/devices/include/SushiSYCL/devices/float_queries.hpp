/**************************************************************************/
/* float_queries.hpp                                                      */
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
 * @file float_queries.hpp
 * @brief Declares the questions about a device's floating-point arithmetic.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/devices/device_question.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace info
        {
            /// @brief Names one property of the arithmetic of a type.
            enum class fp_config : std::uint8_t
            {
                denorm,                        /**< Keeps numbers below the least normal one. */
                inf_nan,                       /**< Has infinities and NaNs. */
                round_to_nearest,              /**< Rounds to the nearest, a tie to the even one. */
                round_to_zero,                 /**< Can round towards zero. */
                round_to_inf,                  /**< Can round towards either infinity. */
                fma,                           /**< Multiplies and adds with one rounding. */
                correctly_rounded_divide_sqrt, /**< Rounds quotients and roots correctly. */
                soft_float,                    /**< Adds and multiplies in software. */
            };

            namespace device
            {
                /// @brief Asks for the features of `half`; a device without `aspect::fp16` has none.
                struct half_fp_config : SushiSYCL::Api::ListQuestion<half_fp_config, fp_config>
                {
                        static constexpr const char* K_QUERY = "half_fp_config";
                };

                /// @brief Asks for the features of `float`.
                struct single_fp_config : SushiSYCL::Api::ListQuestion<single_fp_config, fp_config>
                {
                        static constexpr const char* K_QUERY = "single_fp_config";
                };

                /// @brief Asks for the features of `double`; a device without `aspect::fp64` has none.
                struct double_fp_config : SushiSYCL::Api::ListQuestion<double_fp_config, fp_config>
                {
                        static constexpr const char* K_QUERY = "double_fp_config";
                };
            } // namespace device
        } // namespace info
    } // namespace sushisycl_v0
} // namespace sycl
