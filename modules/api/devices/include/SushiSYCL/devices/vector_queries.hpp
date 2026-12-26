/**************************************************************************/
/* vector_queries.hpp                                                     */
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
 * @file vector_queries.hpp
 * @brief Declares the questions about the width of a device's vectors.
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
        namespace info::device
        {
            /// @brief Asks how many `char`s a register of a work-item holds.
            struct native_vector_width_char
                : SushiSYCL::Api::NumberQuestion<native_vector_width_char, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_char";
            };

            /// @brief Asks how many `short`s a register of a work-item holds.
            struct native_vector_width_short
                : SushiSYCL::Api::NumberQuestion<native_vector_width_short, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_short";
            };

            /// @brief Asks how many `int`s a register of a work-item holds.
            struct native_vector_width_int
                : SushiSYCL::Api::NumberQuestion<native_vector_width_int, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_int";
            };

            /// @brief Asks how many `long`s a register of a work-item holds.
            struct native_vector_width_long
                : SushiSYCL::Api::NumberQuestion<native_vector_width_long, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_long";
            };

            /// @brief Asks how many `long long`s a register of a work-item holds.
            struct native_vector_width_long_long
                : SushiSYCL::Api::NumberQuestion<native_vector_width_long_long, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_long_long";
            };

            /// @brief Asks how many `float`s a register of a work-item holds.
            struct native_vector_width_float
                : SushiSYCL::Api::NumberQuestion<native_vector_width_float, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_float";
            };

            /// @brief Asks how many `double`s a register of a work-item holds; 0 without `fp64`.
            struct native_vector_width_double
                : SushiSYCL::Api::NumberQuestion<native_vector_width_double, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_double";
            };

            /// @brief Asks how many `half`s a register of a work-item holds; 0 without `fp16`.
            struct native_vector_width_half
                : SushiSYCL::Api::NumberQuestion<native_vector_width_half, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_half";
            };

            /// @brief Asks how many `char`s a kernel does best to put in a vector.
            struct preferred_vector_width_char
                : SushiSYCL::Api::NumberQuestion<preferred_vector_width_char, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_char";
            };

            /// @brief Asks how many `short`s a kernel does best to put in a vector.
            struct preferred_vector_width_short
                : SushiSYCL::Api::NumberQuestion<preferred_vector_width_short, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_short";
            };

            /// @brief Asks how many `int`s a kernel does best to put in a vector.
            struct preferred_vector_width_int
                : SushiSYCL::Api::NumberQuestion<preferred_vector_width_int, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_int";
            };

            /// @brief Asks how many `long`s a kernel does best to put in a vector.
            struct preferred_vector_width_long
                : SushiSYCL::Api::NumberQuestion<preferred_vector_width_long, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_long";
            };

            /// @brief Asks how many `long long`s a kernel does best to put in a vector.
            struct preferred_vector_width_long_long
                : SushiSYCL::Api::NumberQuestion<preferred_vector_width_long_long, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_long_long";
            };

            /// @brief Asks how many `float`s a kernel does best to put in a vector.
            struct preferred_vector_width_float
                : SushiSYCL::Api::NumberQuestion<preferred_vector_width_float, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_float";
            };

            /// @brief Asks how many `double`s a kernel does best to put in a vector; 0 without `fp64`.
            struct preferred_vector_width_double
                : SushiSYCL::Api::NumberQuestion<preferred_vector_width_double, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_double";
            };

            /// @brief Asks how many `half`s a kernel does best to put in a vector; 0 without `fp16`.
            struct preferred_vector_width_half
                : SushiSYCL::Api::NumberQuestion<preferred_vector_width_half, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "vector_width_half";
            };
        } // namespace info::device
    } // namespace sushisycl_v0
} // namespace sycl
