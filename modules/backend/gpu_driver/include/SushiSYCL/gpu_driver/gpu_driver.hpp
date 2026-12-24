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

#include <memory>

#include <SushiSYCL/external_resources/external_memory.hpp>
#include <SushiSYCL/gpu_driver/cooperative_calls.hpp>
#include <SushiSYCL/gpu_driver/event_calls.hpp>
#include <SushiSYCL/gpu_driver/external_semaphore_calls.hpp>
#include <SushiSYCL/gpu_driver/graph_calls.hpp>
#include <SushiSYCL/gpu_driver/memory_calls.hpp>
#include <SushiSYCL/gpu_driver/module_calls.hpp>
#include <SushiSYCL/gpu_driver/ordered_memory_calls.hpp>
#include <SushiSYCL/gpu_driver/peer_calls.hpp>
#include <SushiSYCL/gpu_driver/stream_calls.hpp>

namespace SushiSYCL::GpuBackend
{
    /**
     * @brief Holds what speaks to the driver for one open device; a vendor's plugin fills it in.
     *
     * The first four parts are always there. Each of the others is null where the device lacks what
     * it does. The device closes when the last part is gone.
     */
    struct GpuDriver
    {
            std::unique_ptr<StreamCalls> streams;              /**< Gives work to streams. */
            std::unique_ptr<EventCalls> events;                /**< Makes and asks events. */
            std::unique_ptr<MemoryCalls> memory;               /**< Allocates. */
            std::unique_ptr<ModuleCalls> modules;              /**< Loads code. */
            std::unique_ptr<OrderedMemoryCalls> ordered_memory; /**< Allocates in a stream. */
            std::unique_ptr<CooperativeCalls> cooperation;     /**< Runs all groups at once. */
            std::unique_ptr<Runtime::ExternalMemoryCapability>
                external_memory; /**< Imports memory. */
            std::unique_ptr<ExternalSemaphoreCalls> external_semaphores; /**< Imports semaphores. */
            std::unique_ptr<PeerCalls> peers;   /**< Opens the memory of other devices. */
            std::unique_ptr<GraphCalls> graphs; /**< Runs a whole graph at once. */
    };
} // namespace SushiSYCL::GpuBackend
