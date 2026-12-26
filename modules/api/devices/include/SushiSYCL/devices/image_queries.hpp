/**************************************************************************/
/* image_queries.hpp                                                      */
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
 * @file image_queries.hpp
 * @brief Declares the questions about a device's images; no device has `aspect::image`.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/devices/device_question.hpp>

namespace SushiSYCL::Api
{
    /// @brief Is a question for a limit of images, a @p Number that is 0 without `aspect::image`.
    template <typename Number>
    struct ImageQuestion : DeviceQuestion
    {
            using return_type = Number;

            /// @brief Returns 0.
            static return_type read(DeviceHandle /*device*/) noexcept
            {
                return 0;
            }
    };
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace info::device
        {
            /// @brief Asks how many images a kernel reads at most.
            struct max_read_image_args : SushiSYCL::Api::ImageQuestion<std::uint32_t>
            {
            };

            /// @brief Asks how many images a kernel writes at most.
            struct max_write_image_args : SushiSYCL::Api::ImageQuestion<std::uint32_t>
            {
            };

            /// @brief Asks for the widest image of one or two dimensions, in pixels.
            struct image2d_max_width : SushiSYCL::Api::ImageQuestion<std::size_t>
            {
            };

            /// @brief Asks for the highest image of two dimensions, in pixels.
            struct image2d_max_height : SushiSYCL::Api::ImageQuestion<std::size_t>
            {
            };

            /// @brief Asks for the widest image of three dimensions, in pixels.
            struct image3d_max_width : SushiSYCL::Api::ImageQuestion<std::size_t>
            {
            };

            /// @brief Asks for the highest image of three dimensions, in pixels.
            struct image3d_max_height : SushiSYCL::Api::ImageQuestion<std::size_t>
            {
            };

            /// @brief Asks for the deepest image of three dimensions, in pixels.
            struct image3d_max_depth : SushiSYCL::Api::ImageQuestion<std::size_t>
            {
            };

            /// @brief Asks for the largest image over a buffer, in pixels.
            struct image_max_buffer_size : SushiSYCL::Api::ImageQuestion<std::size_t>
            {
            };

            /// @brief Asks how many samplers a kernel uses at most.
            struct max_samplers : SushiSYCL::Api::ImageQuestion<std::uint32_t>
            {
            };
        } // namespace info::device
    } // namespace sushisycl_v0
} // namespace sycl
