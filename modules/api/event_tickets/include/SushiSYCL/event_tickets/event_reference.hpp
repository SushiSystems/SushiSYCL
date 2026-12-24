/**************************************************************************/
/* event_reference.hpp                                                    */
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
 * @file event_reference.hpp
 * @brief Declares how a program names a command of a queue to the library.
 * @author Mustafa Garip
 * @see modules/api/event_tickets/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

namespace SushiSYCL::Api
{
    struct MarkList;
    class SharedQueue;

    /// @brief Names one command of a queue.
    struct EventTicket
    {
            /// @brief Stands for the lane of a host task that runs beside the lanes.
            static constexpr std::uint32_t K_BESIDE_THE_LANES = ~std::uint32_t{0};

            /// @brief Stands for the lane of a command that a graph has in place of the device.
            static constexpr std::uint32_t K_IN_A_GRAPH = K_BESIDE_THE_LANES - 1;

            std::uint64_t submission = 0; /**< Numbers the commands of the queue. */
            std::uint64_t sequence = 0;   /**< Numbers the commands of the queue's lane, if any. */
            std::uint32_t lane = 0;       /**< Names the lane that has the command, if any. */
    };

    /// @brief Names one command of any queue; one without a queue has ended.
    struct EventReference
    {
            SharedQueue* queue = nullptr; /**< Points to the queue, which outlives the use. */
            EventTicket ticket;           /**< Names the command. */
    };

    /// @brief Lists the commands another one starts behind.
    struct Dependencies
    {
            const EventReference* events = nullptr; /**< Points to the first of them. */
            std::size_t count = 0;                  /**< Counts them. */
            const MarkList* marks = nullptr;        /**< Points to marks beside them, or is null. */
    };
} // namespace SushiSYCL::Api
