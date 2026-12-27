/**************************************************************************/
/* host_access.cpp                                                        */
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
 * @file host_access.cpp
 * @brief Enters an access of the host into a buffer and waits for its data.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/host_access.hpp>

#include <mutex>
#include <utility>
#include <vector>

#include <SushiSYCL/shared_buffer/access_user.hpp>
#include <SushiSYCL/shared_buffer/earlier_users.hpp>
#include <SushiSYCL/shared_buffer/shared_buffer.hpp>

namespace SushiSYCL::Api
{
    Result<std::unique_ptr<HostAccess>> HostAccess::begin(const BufferAccess& access,
                                                          void*& address)
    {
        const Result<void*> placed = access.buffer->place(nullptr);
        if (!placed)
        {
            return placed.status();
        }
        Result<Runtime::HostPoint> begun = Runtime::HostPoint::create({});
        Result<Runtime::HostPoint> ended = Runtime::HostPoint::create({});
        if (!begun || !ended)
        {
            return Status::OutOfHostMemory;
        }
        std::unique_ptr<HostAccess> made(
            new HostAccess(*access.buffer, std::move(begun).value(), std::move(ended).value()));
        if (const Status waited = made->wait_for(access); waited != Status::Ok)
        {
            return waited;
        }
        address = placed.value();
        return made;
    }

    HostAccess::HostAccess(SharedBuffer& buffer, Runtime::HostPoint begun, Runtime::HostPoint ended)
        : buffer_(buffer),
          use_(buffer.begin_use()),
          begun_(std::move(begun)),
          ended_(std::move(ended))
    {
        buffer_.retain();
    }

    HostAccess::~HostAccess()
    {
        ended_.reach(Status::Ok);
        buffer_.release();
    }

    Status HostAccess::wait_for(const BufferAccess& access)
    {
        std::vector<AccessUser> replaced;
        EarlierUsers earlier;
        {
            const std::scoped_lock lock(buffer_);
            const Status prepared = buffer_.prepare(access, nullptr, earlier, replaced);
            if (prepared != Status::Ok)
            {
                return prepared;
            }
            buffer_.enter(access, nullptr, AccessUser(begun_.mark(), ended_.mark()), replaced);
        }
        const Status waited = earlier.wait_for_data();
        begun_.reach(Status::Ok);
        return waited;
    }
} // namespace SushiSYCL::Api
