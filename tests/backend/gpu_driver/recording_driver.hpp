/**************************************************************************/
/* recording_driver.hpp                                                   */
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
 * @file recording_driver.hpp
 * @brief Declares a driver that writes down every call of the shared logic.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#pragma once

#include <memory>
#include <utility>

#include <SushiSYCL/gpu_driver/gpu_device.hpp>
#include <SushiSYCL/gpu_driver/gpu_driver.hpp>

#include "driver_record.hpp"
#include "recording_cooperation.hpp"
#include "recording_events.hpp"
#include "recording_external_memory.hpp"
#include "recording_external_semaphores.hpp"
#include "recording_graphs.hpp"
#include "recording_memory.hpp"
#include "recording_modules.hpp"
#include "recording_ordered_memory.hpp"
#include "recording_peers.hpp"
#include "recording_streams.hpp"

/// @brief Returns a driver with the parts @p record says it has, which write to @p record.
inline SushiSYCL::GpuBackend::GpuDriver recording_driver(DriverRecord& record)
{
    SushiSYCL::GpuBackend::GpuDriver driver;
    driver.streams = std::make_unique<RecordingStreams>(record);
    driver.events = std::make_unique<RecordingEvents>(record);
    driver.memory = std::make_unique<RecordingMemory>(record);
    driver.modules = std::make_unique<RecordingModules>(record);
    if (record.has_memory_pools)
    {
        driver.ordered_memory = std::make_unique<RecordingOrderedMemory>(record);
    }
    if (record.launches_together)
    {
        driver.cooperation = std::make_unique<RecordingCooperation>(record);
    }
    if (record.shares_with_others)
    {
        driver.external_memory = std::make_unique<RecordingExternalMemory>(record);
        driver.external_semaphores = std::make_unique<RecordingExternalSemaphores>(record);
        driver.peers = std::make_unique<RecordingPeers>(record);
    }
    if (record.has_graphs)
    {
        driver.graphs = std::make_unique<RecordingGraphs>(record);
    }
    return driver;
}

/// @brief Returns an open context over a driver that writes to @p record.
inline std::unique_ptr<SushiSYCL::Runtime::Context> open_recorded(DriverRecord& record)
{
    SushiSYCL::GpuBackend::GpuDevice device(
        {},
        [&record]() -> SushiSYCL::Result<SushiSYCL::GpuBackend::GpuDriver>
        {
            return recording_driver(record);
        });
    return device.open_context().value();
}
