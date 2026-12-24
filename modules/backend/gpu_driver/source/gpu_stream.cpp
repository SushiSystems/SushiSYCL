/**************************************************************************/
/* gpu_stream.cpp                                                         */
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
 * @file gpu_stream.cpp
 * @brief Turns the commands of the runtime into calls of a GPU's driver.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "gpu_stream.hpp"

#include <array>
#include <cstdint>
#include <limits>

#include <SushiSYCL/launch_groups/launch_groups.hpp>
#include <SushiSYCL/logging/log.hpp>

#include "gpu_driver_log_category.hpp"
#include "gpu_kernel_loader.hpp"
#include "gpu_marker.hpp"

namespace SushiSYCL::GpuBackend
{
    namespace
    {
        /// @brief Is the largest distance between two rows either driver takes.
        constexpr std::size_t K_LARGEST_STRIDE = 0x7fffffff;

        /// @brief Returns @p values in the width of a driver's call.
        /// @pre Each value fits.
        std::array<std::uint32_t, 3> narrow(const std::array<std::uint64_t, 3>& values) noexcept
        {
            return {static_cast<std::uint32_t>(values[0]), static_cast<std::uint32_t>(values[1]),
                    static_cast<std::uint32_t>(values[2])};
        }

        /// @brief Returns @p pointer moved by @p bytes.
        void* moved(void* pointer, std::size_t bytes) noexcept
        {
            return static_cast<std::byte*>(pointer) + bytes;
        }

        /// @brief Returns @p pointer moved by @p bytes.
        const void* moved(const void* pointer, std::size_t bytes) noexcept
        {
            return static_cast<const std::byte*>(pointer) + bytes;
        }
    } // namespace

    GpuStream::GpuStream(StreamCalls& calls, StreamHandle stream) noexcept
        : calls_(calls), stream_(stream)
    {
    }

    GpuStream::~GpuStream()
    {
        // The driver logs a failure, and nobody is left to return it to.
        static_cast<void>(calls_.synchronise(stream_));
        calls_.destroy_stream(stream_);
    }

    Status GpuStream::launch(const Runtime::KernelLaunch& launch)
    {
        const Runtime::LaunchGroups groups = Runtime::launch_groups(launch);
        if (groups.is_empty())
        {
            return Status::Ok;
        }
        if (!Runtime::is_within(groups, calls_.grid_limits()) ||
            launch.dynamic_local_size > std::numeric_limits<std::uint32_t>::max())
        {
            SY_LOG_ERROR(K_GPU_DRIVER_LOG_CATEGORY,
                         "{}x{}x{} groups of {}x{}x{} work-items with {} bytes of local memory are "
                         "more than one launch of the device takes; the launch is refused",
                         groups.counts[0], groups.counts[1], groups.counts[2], groups.sizes[0],
                         groups.sizes[1], groups.sizes[2], launch.dynamic_local_size);
            return Status::Unsupported;
        }
        const auto& kernel = *static_cast<const LoadedKernel*>(launch.kernel);
        if (kernel.argument_size && *kernel.argument_size != launch.argument_size)
        {
            SY_LOG_ERROR(K_GPU_DRIVER_LOG_CATEGORY,
                         "the kernel takes {} bytes on the device and the host gives it {}, so the "
                         "two were compiled from different sources; the launch is refused",
                         *kernel.argument_size, launch.argument_size);
            return Status::BackendFailure;
        }
        return calls_.launch(stream_, {kernel.function, narrow(groups.counts), narrow(groups.sizes),
                                       launch.argument, launch.argument_size,
                                       static_cast<std::uint32_t>(launch.dynamic_local_size)});
    }

    Status GpuStream::copy(void* destination, const void* source, std::size_t size)
    {
        return size == 0 ? Status::Ok : calls_.copy(stream_, destination, source, size);
    }

    Status GpuStream::copy_strided(const Runtime::StridedCopy& copy)
    {
        RowCopy rows{copy.destination, copy.destination_row_stride,
                     copy.source,      copy.source_row_stride,
                     copy.row_size,    copy.row_count};
        const bool has_joined_rows =
            copy.row_count == 1 || (copy.destination_row_stride == copy.row_size &&
                                    copy.source_row_stride == copy.row_size);
        if (has_joined_rows)
        {
            // The rows of a slice lie side by side, so each slice is one row.
            rows.row_size *= rows.row_count;
            rows.row_count = copy.slice_count;
            rows.destination_stride = copy.destination_slice_stride;
            rows.source_stride = copy.source_slice_stride;
            return copy_rows(rows);
        }
        for (std::size_t slice = 0; slice < copy.slice_count; ++slice)
        {
            rows.destination = moved(copy.destination, slice * copy.destination_slice_stride);
            rows.source = moved(copy.source, slice * copy.source_slice_stride);
            const Status status = copy_rows(rows);
            if (status != Status::Ok)
            {
                return status;
            }
        }
        return Status::Ok;
    }

    Status GpuStream::copy_rows(const RowCopy& rows)
    {
        if (rows.row_size == 0 || rows.row_count == 0)
        {
            return Status::Ok;
        }
        if (rows.row_count > 1 && rows.destination_stride <= K_LARGEST_STRIDE &&
            rows.source_stride <= K_LARGEST_STRIDE)
        {
            return calls_.copy_rows(stream_, rows);
        }
        for (std::size_t row = 0; row < rows.row_count; ++row)
        {
            const Status status =
                calls_.copy(stream_, moved(rows.destination, row * rows.destination_stride),
                            moved(rows.source, row * rows.source_stride), rows.row_size);
            if (status != Status::Ok)
            {
                return status;
            }
        }
        return Status::Ok;
    }

    Status GpuStream::set(void* destination, Runtime::SetPattern pattern, std::size_t count)
    {
        return count == 0 ? Status::Ok : calls_.set(stream_, destination, pattern, count);
    }

    Status GpuStream::wait_for(const Runtime::Marker& marker)
    {
        return calls_.wait_for(stream_, static_cast<const GpuMarker&>(marker).event());
    }

    Status GpuStream::record(Runtime::Marker& marker)
    {
        return static_cast<GpuMarker&>(marker).record_on(calls_, stream_);
    }

    Status GpuStream::synchronise()
    {
        return calls_.synchronise(stream_);
    }

    StreamHandle GpuStream::handle() const noexcept
    {
        return stream_;
    }
} // namespace SushiSYCL::GpuBackend
