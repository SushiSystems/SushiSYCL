/**************************************************************************/
/* shared_buffer_access.cpp                                               */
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
 * @file shared_buffer_access.cpp
 * @brief Answers the calls of the headers of buffers.
 * @author Mustafa Garip
 * @see modules/api/buffers/README.md
 */

#include <SushiSYCL/buffers/shared_buffer_access.hpp>

#include <memory>

#include <SushiSYCL/library_boundary/at_boundary.hpp>
#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/shared_buffer/command_accesses.hpp>
#include <SushiSYCL/shared_buffer/final_data.hpp>
#include <SushiSYCL/shared_buffer/host_access.hpp>
#include <SushiSYCL/shared_buffer/mutex_keepers.hpp>
#include <SushiSYCL/shared_buffer/shared_buffer.hpp>
#include <SushiSYCL/shared_queue/retired_objects.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status_name.hpp>

#include "buffers_log_category.hpp"

namespace SushiSYCL::Api
{
    namespace
    {
        /// @brief Returns the place where the buffers of the process finish; it is never destroyed,
        /// as the runtime behind them is not.
        RetiredObjects& retired_buffers()
        {
            static RetiredObjects* const buffers = new RetiredObjects;
            return *buffers;
        }

        /// @brief Returns those who hold the mutexes of the program; it is never destroyed either.
        MutexKeepers& mutex_keepers()
        {
            static MutexKeepers* const keepers = new MutexKeepers;
            return *keepers;
        }
    } // namespace

    Status create_buffer(const BufferRequest& request, SharedBuffer*& buffer) noexcept
    {
        return at_boundary("making a buffer",
                           [&]
                           {
                               RetiredObjects& retired = retired_buffers();
                               retired.collect();
                               buffer = std::make_unique<SharedBuffer>(
                                            request, retired,
                                            mutex_keepers().keeper_of(request.host_mutex))
                                            .release();
                               return Status::Ok;
                           });
    }

    void retain_buffer(SharedBuffer& buffer) noexcept
    {
        buffer.retain();
    }

    void release_buffer(SharedBuffer& buffer) noexcept
    {
        buffer.release();
    }

    void end_buffer(SharedBuffer& buffer) noexcept
    {
        const Status ended = at_boundary("the end of a buffer",
                                         [&]
                                         {
                                             return buffer.end();
                                         });
        if (ended != Status::Ok)
        {
            SY_LOG_ERROR(K_BUFFERS_LOG_CATEGORY,
                         "the end of a buffer failed: {}; its final data is lost",
                         status_name(ended));
        }
        buffer.release();
    }

    Status set_final_data(SharedBuffer& buffer, const FinalDataCallbacks& final_data) noexcept
    {
        FinalData exchanged(final_data);
        return at_boundary("a change of a buffer's final data",
                           [&]
                           {
                               buffer.swap_final_data(exchanged);
                               return Status::Ok;
                           });
    }

    Status enable_final_data(SharedBuffer& buffer, bool is_enabled) noexcept
    {
        return at_boundary("a change of a buffer's final data",
                           [&]
                           {
                               buffer.enable_final_data(is_enabled);
                               return Status::Ok;
                           });
    }

    Status place_buffer(SharedQueue& queue, SharedBuffer& buffer, bool is_on_host,
                        void*& address) noexcept
    {
        return at_boundary("the memory of a buffer",
                           [&]
                           {
                               const Result<void*> placed =
                                   buffer.place(is_on_host ? nullptr : &queue.device());
                               address = placed ? placed.value() : nullptr;
                               return placed.status();
                           });
    }

    Status begin_command_accesses(SharedQueue& queue, const BufferAccess* accesses,
                                  std::size_t count, const Dependencies& others,
                                  CommandAccesses*& held, Dependencies& all) noexcept
    {
        return at_boundary("the search for a command's data",
                           [&]
                           {
                               Result<std::unique_ptr<CommandAccesses>> begun =
                                   CommandAccesses::begin(queue, {accesses, count}, others);
                               if (!begun)
                               {
                                   return begun.status();
                               }
                               all = begun.value()->dependencies();
                               held = std::move(begun).value().release();
                               return Status::Ok;
                           });
    }

    void end_command_accesses(CommandAccesses* held, const EventTicket* command) noexcept
    {
        const std::unique_ptr<CommandAccesses> accesses(held);
        if (command != nullptr)
        {
            accesses->enter(*command);
        }
    }

    Status begin_host_access(const BufferAccess& access, HostAccess*& held, void*& address) noexcept
    {
        return at_boundary("a host accessor",
                           [&]
                           {
                               Result<std::unique_ptr<HostAccess>> begun =
                                   HostAccess::begin(access, address);
                               held = begun ? std::move(begun).value().release() : nullptr;
                               return begun.status();
                           });
    }

    void end_host_access(HostAccess* held) noexcept
    {
        delete held;
    }
} // namespace SushiSYCL::Api
