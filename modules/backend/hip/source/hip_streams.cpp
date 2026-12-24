/**************************************************************************/
/* hip_streams.cpp                                                        */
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
 * @file hip_streams.cpp
 * @brief Gives copies to the streams of an AMD GPU.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include "hip_streams.hpp"

#include <cstdint>
#include <utility>

namespace SushiSYCL::HipBackend
{
    namespace
    {
        /// @brief Is the largest count of groups or work-items a launch names, in 32 bits.
        constexpr std::uint64_t K_LARGEST_COUNT = 0xffffffff;

        /// @brief Holds what a launch takes per dimension on every AMD GPU.
        constexpr Runtime::GridLimits K_LIMITS{
            {K_LARGEST_COUNT, K_LARGEST_COUNT, K_LARGEST_COUNT},
            {K_LARGEST_COUNT, K_LARGEST_COUNT, K_LARGEST_COUNT}};
    } // namespace

    HipStreams::HipStreams(std::shared_ptr<const HipDevice> device) noexcept
        : DriverStreams(std::move(device), K_LIMITS)
    {
    }

    Status HipStreams::copy(GpuBackend::StreamHandle stream, void* destination, const void* source,
                            std::size_t size)
    {
        return device().call(device().api().memcpy_async, destination, source, size,
                             K_COPY_BY_ADDRESS, object_of(stream));
    }

    Status HipStreams::copy_rows(GpuBackend::StreamHandle stream, const GpuBackend::RowCopy& rows)
    {
        return device().call(device().api().memcpy_2d_async, rows.destination,
                             rows.destination_stride, rows.source, rows.source_stride,
                             rows.row_size, rows.row_count, K_COPY_BY_ADDRESS, object_of(stream));
    }
} // namespace SushiSYCL::HipBackend
