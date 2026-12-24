/**************************************************************************/
/* level_zero_driver.hpp                                                  */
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
 * @file level_zero_driver.hpp
 * @brief Declares the driver of one open Intel GPU.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

#include <SushiSYCL/gpu_driver/gpu_driver.hpp>
#include <SushiSYCL/level_zero/driver_api.hpp>

#include "device_clock.hpp"
#include "level_zero_context.hpp"
#include "level_zero_external_memory.hpp"
#include "level_zero_external_semaphores.hpp"
#include "level_zero_graphs.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    /**
     * @brief Speaks to Level Zero for one device.
     *
     * A stream is an in-order command list. An event of Level Zero is signalled once, so the
     * event of a marker is a place that holds a new one at every record.
     */
    class LevelZeroDriver final : public GpuBackend::GpuDriver
    {
        public:
            /// @brief Opens @p device in @p context.
            [[nodiscard]] static Result<std::unique_ptr<GpuBackend::GpuDriver>>
            open(std::shared_ptr<LevelZeroContext> context, void* device);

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

            [[nodiscard]] bool has_cooperative_launch() const noexcept override;
            [[nodiscard]] Result<std::uint64_t>
            resident_groups(const GpuBackend::GridLaunch& launch) override;
            Status launch_together(GpuBackend::StreamHandle stream,
                                   const GpuBackend::GridLaunch& launch) override;

            [[nodiscard]] Result<GpuBackend::EventHandle>
            create_event(Runtime::MarkerTiming timing) override;
            void destroy_event(GpuBackend::EventHandle event) noexcept override;
            [[nodiscard]] Result<bool> is_reached(GpuBackend::EventHandle event) override;
            Status wait(GpuBackend::EventHandle event) override;
            [[nodiscard]] Result<float> milliseconds_between(GpuBackend::EventHandle start,
                                                             GpuBackend::EventHandle end) override;

            [[nodiscard]] Result<void*> allocate(Runtime::MemoryKind kind,
                                                 std::size_t size) override;
            Status release(Runtime::MemoryKind kind, void* block) override;
            [[nodiscard]] bool has_ordered_memory() const noexcept override;
            [[nodiscard]] Result<void*> allocate_ordered(GpuBackend::StreamHandle stream,
                                                         std::size_t size) override;
            Status release_ordered(GpuBackend::StreamHandle stream, void* block) override;

            [[nodiscard]] std::vector<GpuBackend::CodeBytes>
            usable_code(const DeviceImage::Image& image) const override;
            [[nodiscard]] Result<GpuBackend::ModuleHandle>
            load_module(GpuBackend::CodeBytes code) override;
            void unload_module(GpuBackend::ModuleHandle module) noexcept override;
            [[nodiscard]] Result<GpuBackend::FunctionHandle>
            find_function(GpuBackend::ModuleHandle module, std::string_view name) override;
            [[nodiscard]] std::optional<std::size_t>
            argument_size(GpuBackend::FunctionHandle function) override;
            [[nodiscard]] Result<Runtime::KernelFacts>
            describe(GpuBackend::FunctionHandle function) override;

            [[nodiscard]] Runtime::ExternalMemoryCapability* external_memory() noexcept override;
            [[nodiscard]] GpuBackend::ExternalSemaphoreCalls*
            external_semaphores() noexcept override;
            [[nodiscard]] GpuBackend::GraphCalls* graphs() noexcept override;

        private:
            /// @brief Holds what the calls need to know about the device.
            struct Traits
            {
                    std::uint32_t queue_group = 0;   /**< Is the group of engines that compute. */
                    bool launches_together = false;  /**< Runs all groups of a launch at once. */
                    DeviceClock clock;               /**< Reads its timer. */
                    Runtime::GridLimits limits;      /**< Limits a launch. */
                    bool imports_memory = false;     /**< Takes memory of Vulkan. */
                    bool imports_semaphores = false; /**< Takes semaphores of Vulkan. */
                    bool runs_lists = false;         /**< Runs lists that were filled before. */
            };

            /// @brief Speaks for @p device in @p context.
            LevelZeroDriver(std::shared_ptr<LevelZeroContext> context, void* device,
                            const Traits& traits) noexcept;

            std::shared_ptr<LevelZeroContext> context_;
            const LevelZeroApi& api_;
            void* device_;
            Traits traits_;
            LevelZeroExternalMemory external_memory_;
            LevelZeroExternalSemaphores external_semaphores_;
            LevelZeroGraphs graphs_;
    };
} // namespace SushiSYCL::LevelZeroBackend
