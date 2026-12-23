/**************************************************************************/
/* shared_buffer_access.hpp                                               */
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
 * @file shared_buffer_access.hpp
 * @brief Declares what the headers of buffers call in the library.
 * @author Mustafa Garip
 * @see modules/api/buffers/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/buffer_requests/buffer_access.hpp>
#include <SushiSYCL/buffer_requests/buffer_request.hpp>
#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/version/export.hpp>

namespace SushiSYCL::Api
{
    class CommandAccesses;
    class HostAccess;

    /**
     * @brief Makes a buffer and gives the caller its first share.
     *
     * The callbacks of @p request belong to the buffer when the call succeeds, and to the caller
     * otherwise.
     */
    [[nodiscard]] SUSHISYCL_API Status create_buffer(const BufferRequest& request,
                                                     SharedBuffer*& buffer) noexcept;

    /// @brief Takes a share of @p buffer, whose copies live as long as somebody has one.
    SUSHISYCL_API void retain_buffer(SharedBuffer& buffer) noexcept;

    /// @brief Gives a share of @p buffer back.
    SUSHISYCL_API void release_buffer(SharedBuffer& buffer) noexcept;

    /**
     * @brief Hands over the final data of @p buffer and gives a share back.
     *
     * It waits for commands when the data goes somewhere, or when the buffer uses memory that is the
     * program's again afterwards, and logs a failure.
     */
    SUSHISYCL_API void end_buffer(SharedBuffer& buffer) noexcept;

    /// @brief Lets @p final_data take the data at the end of @p buffer, in the place of another.
    /// @param final_data Belongs to the buffer from the call on.
    [[nodiscard]] SUSHISYCL_API Status
    set_final_data(SharedBuffer& buffer, const FinalDataCallbacks& final_data) noexcept;

    /// @brief Says whether the data of @p buffer goes anywhere at its end.
    [[nodiscard]] SUSHISYCL_API Status enable_final_data(SharedBuffer& buffer,
                                                         bool is_enabled) noexcept;

    /// @brief Finds the first byte of @p buffer as a command of @p queue sees it, on its device or,
    /// for @p is_on_host, on the host; the first use allocates.
    [[nodiscard]] SUSHISYCL_API Status place_buffer(SharedQueue& queue, SharedBuffer& buffer,
                                                    bool is_on_host, void*& address) noexcept;

    /**
     * @brief Locks the buffers of @p count accesses and brings their data for a command of @p queue.
     * @param accesses Outlive @p held.
     * @param others Names what the command waits for beside them.
     * @param held Goes to `end_command_accesses` on the same thread once the command is given.
     * @param all Gets everything the command waits for, valid while @p held is.
     * @pre `place_buffer` was called for each access.
     */
    [[nodiscard]] SUSHISYCL_API Status begin_command_accesses(
        SharedQueue& queue, const BufferAccess* accesses, std::size_t count,
        const Dependencies& others, CommandAccesses*& held, Dependencies& all) noexcept;

    /// @brief Notes @p command, unless it is null, in the buffers of @p held and unlocks them.
    SUSHISYCL_API void end_command_accesses(CommandAccesses* held,
                                            const EventTicket* command) noexcept;

    /// @brief Waits until the host has the data of @p access, and holds back the commands in
    /// conflict with it until `end_host_access`.
    /// @param address Gets the address of the buffer's first byte.
    [[nodiscard]] SUSHISYCL_API Status begin_host_access(const BufferAccess& access,
                                                         HostAccess*& held,
                                                         void*& address) noexcept;

    /// @brief Ends the access @p held.
    SUSHISYCL_API void end_host_access(HostAccess* held) noexcept;
} // namespace SushiSYCL::Api
