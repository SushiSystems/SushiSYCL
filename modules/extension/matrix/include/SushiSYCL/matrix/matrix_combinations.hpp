/**************************************************************************/
/* matrix_combinations.hpp                                                */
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
 * @file matrix_combinations.hpp
 * @brief Declares the list of matrix products a device computes.
 * @author Mustafa Garip
 * @see modules/extension/matrix/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/devices/device_question.hpp>
#include <SushiSYCL/matrix/matrix_type.hpp>
#include <SushiSYCL/status/status.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            namespace matrix
            {
                /**
                 * @brief Holds the shapes and the element types of a product `d = a * b + c`.
                 *
                 * `a` has M rows and K columns, `b` K rows and N columns. A largest extent of 0 says
                 * that the extent beside it is the only one.
                 */
                struct combination
                {
                        std::size_t max_msize; /**< Limits M. */
                        std::size_t max_nsize; /**< Limits N. */
                        std::size_t max_ksize; /**< Limits K. */
                        std::size_t msize;     /**< Is M. */
                        std::size_t nsize;     /**< Is N. */
                        std::size_t ksize;     /**< Is K. */
                        matrix_type atype;     /**< Names the elements of `a`. */
                        matrix_type btype;     /**< Names the elements of `b`. */
                        matrix_type ctype;     /**< Names the elements of `c`. */
                        matrix_type dtype;     /**< Names the elements of `d`. */
                };
            } // namespace matrix

            namespace info::device
            {
                /// @brief Asks which products of matrices the device's sub-groups compute.
                struct matrix_combinations : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = std::vector<matrix::combination>;

                        /// @brief Returns the answer of @p device, empty for one without any.
                        static return_type read(SushiSYCL::Api::DeviceHandle device)
                        {
                            std::uint64_t answer = 0;
                            const SushiSYCL::Status status =
                                SushiSYCL::Api::ask_number(device, "half_product_edge", answer);
                            if (status != SushiSYCL::Status::Ok || answer == 0)
                            {
                                return {};
                            }
                            const auto edge = static_cast<std::size_t>(answer);
                            using matrix::matrix_type;
                            return {{0, 0, 0, edge, edge, edge, matrix_type::fp16,
                                     matrix_type::fp16, matrix_type::fp32, matrix_type::fp32}};
                        }
                };
            } // namespace info::device
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
