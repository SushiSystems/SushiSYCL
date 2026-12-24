/**************************************************************************/
/* stream_calls.hpp                                                       */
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
 * @file stream_calls.hpp
 * @brief Declares the calls of a GPU's driver that give commands to a stream.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/launch_groups/launch_groups.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Holds a launch as the driver takes it; the last dimension varies fastest.
    struct GridLaunch
    {
            FunctionHandle kernel{};               /**< Names the kernel. */
            std::array<std::uint32_t, 3> counts{}; /**< Counts the groups. */
            std::array<std::uint32_t, 3> sizes{};  /**< Counts the work-items of a group. */
            const void* argument = nullptr;        /**< Points to the kernel object. */
            std::size_t argument_size = 0;         /**< Counts its bytes. */
            std::uint32_t dynamic_local_size = 0;  /**< Counts a group's dynamic local memory. */

            /// @brief Returns whether the launch has no group.
            [[nodiscard]] constexpr bool is_empty() const noexcept
            {
                return counts[0] == 0 || counts[1] == 0 || counts[2] == 0;
            }
    };

    /// @brief Holds a copy of equal rows; distances are in bytes.
    struct RowCopy
    {
            void* destination = nullptr;        /**< Points to the first row written. */
            std::size_t destination_stride = 0; /**< Parts the rows written. */
            const void* source = nullptr;       /**< Points to the first row read. */
            std::size_t source_stride = 0;      /**< Parts the rows read. */
            std::size_t row_size = 0;           /**< Counts the bytes of a row. */
            std::size_t row_count = 0;          /**< Counts the rows. */
    };

    /**
     * @brief Gives commands to the streams of one device.
     *
     * Every call returns before its command has run, logs the driver's reason when it fails, and
     * may come from any thread, though only from one at a time for one stream.
     */
    class StreamCalls
    {
        public:
            virtual ~StreamCalls() = default;

            /// @brief Returns what `launch` takes per dimension.
            [[nodiscard]] virtual Runtime::GridLimits grid_limits() const noexcept = 0;

            /// @brief Creates a stream that waits for no other one.
            [[nodiscard]] virtual Result<StreamHandle> create_stream() = 0;

            /// @brief Destroys @p stream.
            /// @pre Every command of the stream has ended.
            virtual void destroy_stream(StreamHandle stream) noexcept = 0;

            /// @brief Blocks the calling thread until @p stream has run every command.
            virtual Status synchronise(StreamHandle stream) = 0;

            /// @brief Launches a kernel and copies its argument first.
            virtual Status launch(StreamHandle stream, const GridLaunch& launch) = 0;

            /// @brief Copies @p size bytes, more than none.
            virtual Status copy(StreamHandle stream, void* destination, const void* source,
                                std::size_t size) = 0;

            /// @brief Copies rows; no stride is over 2 GiB and no row and no copy is empty.
            virtual Status copy_rows(StreamHandle stream, const RowCopy& rows) = 0;

            /// @brief Writes @p pattern @p count times, more than none.
            virtual Status set(StreamHandle stream, void* destination, Runtime::SetPattern pattern,
                               std::size_t count) = 0;

            /// @brief Holds the commands that follow in @p stream until @p event is reached.
            virtual Status wait_for(StreamHandle stream, EventHandle event) = 0;

            /// @brief Records @p event behind the commands of @p stream.
            virtual Status record(StreamHandle stream, EventHandle event) = 0;
    };
} // namespace SushiSYCL::GpuBackend
