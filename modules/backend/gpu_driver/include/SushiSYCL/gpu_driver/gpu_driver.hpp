/**************************************************************************/
/* gpu_driver.hpp                                                         */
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
 * @file gpu_driver.hpp
 * @brief Joins the calls a context makes to the driver of one GPU.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <SushiSYCL/gpu_driver/cooperative_calls.hpp>
#include <SushiSYCL/external_resources/external_memory.hpp>
#include <SushiSYCL/gpu_driver/event_calls.hpp>
#include <SushiSYCL/gpu_driver/external_semaphore_calls.hpp>
#include <SushiSYCL/gpu_driver/graph_calls.hpp>
#include <SushiSYCL/gpu_driver/memory_calls.hpp>
#include <SushiSYCL/gpu_driver/module_calls.hpp>
#include <SushiSYCL/gpu_driver/peer_calls.hpp>
#include <SushiSYCL/gpu_driver/stream_calls.hpp>

namespace SushiSYCL::GpuBackend
{
    /**
     * @brief Speaks to the driver for one open device; a vendor's plugin implements it.
     *
     * Its destructor closes the device. What only some devices do has an object of its own, which
     * lives as long as the driver.
     */
    class GpuDriver : public StreamCalls,
                      public CooperativeCalls,
                      public EventCalls,
                      public MemoryCalls,
                      public ModuleCalls
    {
        public:
            ~GpuDriver() override = default;

            /// @brief Returns what imports memory, or null when the device does not.
            [[nodiscard]] virtual Runtime::ExternalMemoryCapability* external_memory() noexcept
            {
                return nullptr;
            }

            /// @brief Returns what imports semaphores, or null when the device does not.
            [[nodiscard]] virtual ExternalSemaphoreCalls* external_semaphores() noexcept
            {
                return nullptr;
            }

            /// @brief Returns what opens the memory of other devices, or null when nothing does.
            [[nodiscard]] virtual PeerCalls* peers() noexcept
            {
                return nullptr;
            }

            /// @brief Returns what runs a whole graph at once, or null when the device gets its
            /// commands one by one.
            [[nodiscard]] virtual GraphCalls* graphs() noexcept
            {
                return nullptr;
            }
    };
} // namespace SushiSYCL::GpuBackend
