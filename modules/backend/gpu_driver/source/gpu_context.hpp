/**************************************************************************/
/* gpu_context.hpp                                                        */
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
 * @file gpu_context.hpp
 * @brief Declares the context of a GPU.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <memory>
#include <optional>
#include <string_view>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/gpu_driver/gpu_driver.hpp>

#include "event_clock.hpp"
#include "gpu_allocations.hpp"
#include "gpu_cooperation.hpp"
#include "gpu_external_memory.hpp"
#include "gpu_external_semaphores.hpp"
#include "gpu_graphs.hpp"
#include "gpu_kernel_loader.hpp"
#include "gpu_memory.hpp"
#include "gpu_ordered_memory.hpp"
#include "gpu_peers.hpp"

namespace SushiSYCL::GpuBackend
{
    /// @brief Owns the driver of an open device and everything made through it.
    class GpuContext final : public Runtime::Context
    {
        public:
            /// @brief Takes over @p driver.
            explicit GpuContext(GpuDriver driver) noexcept;

            [[nodiscard]] Result<std::unique_ptr<Runtime::Stream>> create_stream() override;
            [[nodiscard]] Result<std::unique_ptr<Runtime::Marker>>
            create_marker(Runtime::MarkerTiming timing) override;
            [[nodiscard]] Runtime::Memory& memory() noexcept override;
            [[nodiscard]] Runtime::KernelLoader& kernels() noexcept override;

            /// @brief Returns how other devices name this one, or nothing when it has no peers.
            [[nodiscard]] std::optional<PeerDevice> peer_device() const noexcept;

        private:
            [[nodiscard]] void* find_capability(std::string_view name) noexcept override;

            GpuDriver driver_;
            GpuAllocations allocations_;
            GpuMemory memory_;
            std::optional<GpuOrderedMemory> ordered_memory_;
            std::optional<GpuCooperation> cooperation_;
            std::optional<GpuExternalMemory> external_memory_;
            std::optional<GpuExternalSemaphores> external_semaphores_;
            std::optional<GpuPeers> peers_;
            std::optional<GpuGraphs> graphs_;
            GpuKernelLoader kernels_;
            EventClock clock_;
    };
} // namespace SushiSYCL::GpuBackend
