/**************************************************************************/
/* ticketed_event.hpp                                                     */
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
 * @file ticketed_event.hpp
 * @brief Declares TicketedEvent, an event of HIP and the ticket written before it.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#pragma once

#include <SushiSYCL/gpu_driver/driver_handles.hpp>

#include "completion_tickets.hpp"

namespace SushiSYCL::HipBackend
{
    /// @brief Is what an `EventHandle` of `TicketedEvents` names.
    struct TicketedEvent
    {
            GpuBackend::EventHandle event{}; /**< Names the event of HIP. */
            TicketSlot* slot = nullptr;      /**< Points to the ticket of its last record. */
    };
} // namespace SushiSYCL::HipBackend
