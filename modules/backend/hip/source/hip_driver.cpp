/**************************************************************************/
/* hip_driver.cpp                                                         */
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
 * @file hip_driver.cpp
 * @brief Puts the driver of an AMD GPU together.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include <SushiSYCL/hip/hip_driver.hpp>

#include <utility>

#include <SushiSYCL/cuda_interface/shared_parts.hpp>

#include "completion_tickets.hpp"
#include "hip_graphs.hpp"
#include "hip_modules.hpp"
#include "hip_semaphore_kinds.hpp"
#include "hip_streams.hpp"
#include "hip_vendor.hpp"
#include "hip_wait_check.hpp"
#include "ticketed_events.hpp"
#include "ticketed_streams.hpp"

namespace SushiSYCL::HipBackend
{
    namespace
    {
        /// @brief Puts tickets behind what the streams and events of @p driver wait for.
        void add_tickets(GpuBackend::GpuDriver& driver, std::shared_ptr<const HipDevice> device)
        {
            const auto tickets = std::make_shared<CompletionTickets>(std::move(device));
            driver.streams = std::make_unique<TicketedStreams>(std::move(driver.streams), tickets);
            driver.events = std::make_unique<TicketedEvents>(std::move(driver.events), tickets);
        }
    } // namespace

    Result<GpuBackend::GpuDriver> open_hip_driver(std::shared_ptr<const HipApi> api, int device)
    {
        return open_checked_hip_driver(std::move(api), device, hip_wait_check());
    }

    Result<GpuBackend::GpuDriver> open_checked_hip_driver(std::shared_ptr<const HipApi> api,
                                                          int device, WaitCheck check)
    {
        const Result<std::shared_ptr<const HipDevice>> opened =
            HipDevice::open(std::move(api), device);
        if (!opened)
        {
            return opened.status();
        }
        GpuBackend::GpuDriver driver = CudaInterface::shared_parts<HipVendor>(opened.value());
        driver.streams = std::make_unique<HipStreams>(opened.value());
        driver.modules = std::make_unique<HipModules>(opened.value());
        driver.graphs = std::make_unique<HipGraphs>(opened.value());
        if (hip_semaphore_kinds().empty())
        {
            driver.external_semaphores = nullptr;
        }
        if (check == WaitCheck::Ticket)
        {
            add_tickets(driver, opened.value());
        }
        return driver;
    }
} // namespace SushiSYCL::HipBackend
