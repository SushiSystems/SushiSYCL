/**************************************************************************/
/* completion_tickets.hpp                                                 */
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
 * @file completion_tickets.hpp
 * @brief Declares CompletionTickets, numbers a GPU writes behind the commands of a stream.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#pragma once

#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <vector>

#include <SushiSYCL/cuda_interface/driver_memory.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

#include "hip_vendor.hpp"

namespace SushiSYCL::HipBackend
{
    /// @brief Holds a word of the host and the last number a stream was told to write there.
    struct TicketSlot
    {
            std::uint32_t* word = nullptr; /**< Points to the word. */
            std::uint32_t ticket = 0;      /**< Is the number the word ends up with. */
    };

    /**
     * @brief Tells the end of a command from a wait that returned without it.
     *
     * The GPU writes the ticket after the commands before it, so a wait that ends while the ticket is
     * missing waited for commands that never ran. Any thread may call it, though only one at a time
     * for one slot.
     */
    class CompletionTickets final
    {
        public:
            /// @brief Allocates and writes through @p device.
            explicit CompletionTickets(std::shared_ptr<const HipDevice> device) noexcept;

            CompletionTickets(const CompletionTickets&) = delete;
            CompletionTickets& operator=(const CompletionTickets&) = delete;
            CompletionTickets(CompletionTickets&&) = delete;
            CompletionTickets& operator=(CompletionTickets&&) = delete;

            /// @brief Frees every word.
            /// @pre The streams of the device are gone.
            ~CompletionTickets();

            /// @brief Returns a slot whose ticket is there and which nobody else holds.
            [[nodiscard]] Result<TicketSlot*> take();

            /// @brief Takes @p slot back; nobody gets it before its ticket is there.
            void give_back(TicketSlot* slot) noexcept;

            /// @brief Writes the next ticket of @p slot behind the commands of @p stream.
            Status write(GpuBackend::StreamHandle stream, TicketSlot& slot);

            /// @brief Returns whether the ticket of @p slot is there, else logs the loss of the device.
            /// @pre A wait for what the ticket was written behind has returned.
            /// @return `Status::DeviceLost` without the ticket.
            [[nodiscard]] Status check(const TicketSlot& slot) const;

        private:
            /// @brief Adds a block of words and their slots to the idle ones.
            Status add_block();

            std::shared_ptr<const HipDevice> device_;
            CudaInterface::DriverMemory<HipVendor> memory_;
            std::mutex mutex_;
            std::vector<void*> blocks_;
            std::deque<TicketSlot> slots_;
            std::vector<TicketSlot*> idle_;
    };
} // namespace SushiSYCL::HipBackend
