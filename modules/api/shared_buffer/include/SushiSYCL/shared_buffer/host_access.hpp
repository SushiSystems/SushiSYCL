/**************************************************************************/
/* host_access.hpp                                                        */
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
 * @file host_access.hpp
 * @brief Lets the host use a buffer while commands wait for it.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/buffer_requests/buffer_access.hpp>
#include <SushiSYCL/shared_buffer/mutex_use.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/submission/host_point.hpp>

namespace SushiSYCL::Api
{
    /// @brief Lets the host use a buffer: a later command that needs what the host changes, or
    /// changes what the host uses, waits for its end.
    class HostAccess final
    {
        public:
            /**
             * @brief Waits for the data of @p access on the host, but for no other host access.
             *
             * @param address Gets the address of the buffer's first byte.
             * @return `Status::SelfWait` when the data comes from a command behind the host task that
             *         calls; what the buffer holds is not known then.
             */
            [[nodiscard]] static Result<std::unique_ptr<HostAccess>>
            begin(const BufferAccess& access, void*& address);

            HostAccess(const HostAccess&) = delete;
            HostAccess& operator=(const HostAccess&) = delete;
            HostAccess(HostAccess&&) = delete;
            HostAccess& operator=(HostAccess&&) = delete;

            /// @brief Ends the access; the calling thread issues the commands that waited for it.
            ~HostAccess();

        private:
            /// @brief Takes a share of @p buffer, once the mutex that guards it is locked.
            HostAccess(SharedBuffer& buffer, Runtime::HostPoint begun, Runtime::HostPoint ended);

            /// @brief Brings the data and waits until it is there.
            [[nodiscard]] Status wait_for(const BufferAccess& access);

            SharedBuffer& buffer_;
            MutexUse use_;
            Runtime::HostPoint begun_;
            Runtime::HostPoint ended_;
    };
} // namespace SushiSYCL::Api
