/**************************************************************************/
/* level_zero_streams.hpp                                                 */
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
 * @file level_zero_streams.hpp
 * @brief Declares the calls that give commands to a stream, an in-order command list.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

#include <SushiSYCL/gpu_driver/stream_calls.hpp>

#include "level_zero_context.hpp"
#include "list_commands.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Makes in-order command lists and gives them commands.
    class LevelZeroStreams final : public GpuBackend::StreamCalls
    {
        public:
            /// @brief Makes lists for the engines @p queue_group of @p device, whose launches keep
            /// to @p limits.
            LevelZeroStreams(std::shared_ptr<LevelZeroContext> context, void* device,
                             std::uint32_t queue_group, const Runtime::GridLimits& limits) noexcept;

            [[nodiscard]] Runtime::GridLimits grid_limits() const noexcept override;
            [[nodiscard]] Result<GpuBackend::StreamHandle> create_stream() override;
            void destroy_stream(GpuBackend::StreamHandle stream) noexcept override;
            Status synchronise(GpuBackend::StreamHandle stream) override;
            Status launch(GpuBackend::StreamHandle stream,
                          const GpuBackend::GridLaunch& launch) override;
            Status copy(GpuBackend::StreamHandle stream, void* destination, const void* source,
                        std::size_t size) override;
            Status copy_rows(GpuBackend::StreamHandle stream,
                             const GpuBackend::RowCopy& rows) override;
            Status set(GpuBackend::StreamHandle stream, void* destination,
                       Runtime::SetPattern pattern, std::size_t count) override;
            Status wait_for(GpuBackend::StreamHandle stream,
                            GpuBackend::EventHandle event) override;
            Status record(GpuBackend::StreamHandle stream, GpuBackend::EventHandle event) override;

        private:
            /// @brief Returns what gives commands to @p stream.
            [[nodiscard]] ListCommands commands_of(GpuBackend::StreamHandle stream) const noexcept;

            std::shared_ptr<LevelZeroContext> context_;
            void* device_;
            std::uint32_t queue_group_;
            Runtime::GridLimits limits_;
    };
} // namespace SushiSYCL::LevelZeroBackend
