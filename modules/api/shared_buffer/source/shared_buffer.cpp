/**************************************************************************/
/* shared_buffer.cpp                                                      */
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
 * @file shared_buffer.cpp
 * @brief Moves the data of a buffer to where commands and the host use it.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/shared_buffer.hpp>

#include <algorithm>
#include <cstring>
#include <memory>
#include <optional>
#include <utility>

#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/shared_queue/retired_objects.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/status/status_name.hpp>
#include <SushiSYCL/submission/host_point.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

#include "shared_buffer_log_category.hpp"

namespace SushiSYCL::Api
{
    namespace
    {
        /// @brief Returns whether freeing memory may let an allocation that failed so succeed.
        bool is_out_of_memory(Status status) noexcept
        {
            return status == Status::OutOfDeviceMemory || status == Status::OutOfHostMemory;
        }
    } // namespace

    SharedBuffer::SharedBuffer(const BufferRequest& request, RetiredObjects& retired,
                               std::shared_ptr<MutexKeeper> keeper)
        : retired_(retired),
          all_{0, request.size},
          is_memory_lent_(request.is_memory_lent),
          has_host_data_(request.host_data != nullptr),
          copies_(request),
          regions_(request.size),
          keeper_(std::move(keeper))
    {
        if (request.host_data != nullptr)
        {
            regions_.start_in(K_HOST_MEMORY);
        }
        if (request.read_only != nullptr)
        {
            regions_.start_in(K_READ_ONLY_MEMORY);
        }
        if (keeper_ != nullptr)
        {
            keeper_->add(*this);
        }
        // The callbacks belong to the buffer only once nothing can go wrong any more.
        copies_.take_over(request.host_memory);
        FinalData(request.final_data).swap(final_data_);
    }

    SharedBuffer::~SharedBuffer()
    {
        // Nobody else holds the buffer, so its users stay as they are.
        regions_.visit_all(
            [](const AccessUser& user)
            {
                static_cast<void>(user.wait_for_data());
            });
    }

    void SharedBuffer::retain() noexcept
    {
        shares_.fetch_add(1, std::memory_order_relaxed);
    }

    void SharedBuffer::release() noexcept
    {
        if (shares_.fetch_sub(1, std::memory_order_acq_rel) == 1)
        {
            retired_.retire(std::unique_ptr<SharedBuffer>(this));
        }
    }

    MutexUse SharedBuffer::begin_use() const
    {
        return MutexUse(keeper_);
    }

    void SharedBuffer::lock()
    {
        mutex_.lock();
    }

    void SharedBuffer::unlock() noexcept
    {
        mutex_.unlock();
    }

    Result<void*> SharedBuffer::place(const QueueDevice* device)
    {
        Result<void*> placed = try_place(device);
        if (is_out_of_memory(placed.status()) && retired_.collect_all())
        {
            placed = try_place(device);
        }
        return placed;
    }

    Status SharedBuffer::prepare(const BufferAccess& access, SharedQueue* queue,
                                 EarlierUsers& earlier, std::vector<AccessUser>& replaced)
    {
        const RegionAccess wanted = region_access_of(access, queue);
        if (access.needs_data)
        {
            const Status brought = bring(wanted.bytes, wanted.memory, queue, replaced);
            if (brought != Status::Ok)
            {
                return brought;
            }
        }
        regions_.make_room(wanted.bytes, replaced);
        regions_.visit_earlier(wanted,
                               [&earlier](const AccessUser& user)
                               {
                                   earlier.add(user);
                               });
        return Status::Ok;
    }

    void SharedBuffer::enter(const BufferAccess& access, const SharedQueue* queue,
                             const AccessUser& user, std::vector<AccessUser>& replaced)
    {
        regions_.enter(region_access_of(access, queue), user, replaced);
        was_written_ = was_written_ || access.writes;
        was_used_ = true;
    }

    void SharedBuffer::swap_final_data(FinalData& final_data)
    {
        const std::scoped_lock lock(mutex_);
        final_data_.swap(final_data);
    }

    void SharedBuffer::enable_final_data(bool is_enabled)
    {
        const std::scoped_lock lock(mutex_);
        final_data_.enable(is_enabled);
    }

    Status SharedBuffer::end()
    {
        if (keeper_ == nullptr)
        {
            return finish();
        }
        Status finished = Status::Ok;
        {
            // The program may hold its mutex, so a buffer with nothing left to do lets it be.
            const MutexUse use(has_work_left() ? keeper_ : nullptr);
            finished = finish();
        }
        keeper_->remove(*this);
        // A keeper that waits for the calling host task ends with the retired buffer instead.
        if (finished != Status::SelfWait)
        {
            keeper_.reset();
        }
        return finished;
    }

    bool SharedBuffer::has_work_left()
    {
        const std::scoped_lock lock(mutex_);
        return was_used_ || (was_written_ && final_data_.is_wanted());
    }

    Status SharedBuffer::finish()
    {
        std::vector<AccessUser> replaced;
        EarlierUsers users;
        bool is_wanted = false;
        Status brought = Status::Ok;
        {
            const std::scoped_lock lock(mutex_);
            is_wanted = was_written_ && final_data_.is_wanted();
            if (is_wanted)
            {
                brought = bring_to_host(all_, replaced);
                regions_.visit_earlier({all_, K_HOST_MEMORY, false},
                                       [&users](const AccessUser& user)
                                       {
                                           users.add(user);
                                       });
            }
            if (is_memory_lent_ || keeper_ != nullptr)
            {
                list_all(users);
            }
        }
        const Status waited = users.wait_for_data();
        if (is_wanted && brought == Status::Ok && waited == Status::Ok)
        {
            final_data_.write(copies_.find(K_HOST_MEMORY));
        }
        return brought == Status::Ok ? waited : brought;
    }

    DrainState SharedBuffer::drain_state()
    {
        const std::scoped_lock lock(mutex_);
        DrainState latest = DrainState::Drained;
        regions_.visit_all(
            [&latest](const AccessUser& user)
            {
                latest = std::max(latest, user.drain_state());
            });
        return latest;
    }

    void SharedBuffer::list_users(EarlierUsers& users)
    {
        const std::scoped_lock lock(mutex_);
        list_all(users);
    }

    void SharedBuffer::hand_over()
    {
        if (!take_news())
        {
            return;
        }
        Result<Runtime::HostPoint> change = Runtime::HostPoint::create({});
        // The program may write every byte, so its time counts as an access of the host that writes.
        const BufferAccess whole{this, 0, all_.size(), true, true, true};
        std::vector<AccessUser> replaced;
        EarlierUsers earlier;
        Status brought = change.status();
        {
            const std::scoped_lock lock(mutex_);
            if (brought == Status::Ok)
            {
                brought = prepare(whole, nullptr, earlier, replaced);
            }
            if (brought == Status::Ok)
            {
                const Runtime::Mark& changed = change.value().mark();
                regions_.enter(region_access_of(whole, nullptr), AccessUser(changed, changed),
                               replaced);
            }
        }
        if (brought != Status::Ok)
        {
            SY_LOG_ERROR(K_SHARED_BUFFER_LOG_CATEGORY,
                         "the data of a buffer did not reach the memory its mutex guards: {}",
                         status_name(brought));
            return;
        }
        static_cast<void>(earlier.wait_for_data());
        change.value().reach(Status::Ok);
    }

    bool SharedBuffer::take_news()
    {
        const std::scoped_lock lock(mutex_);
        return std::exchange(was_used_, false) && has_host_data_;
    }

    RegionAccess SharedBuffer::region_access_of(const BufferAccess& access,
                                                const SharedQueue* queue)
    {
        const bool is_on_host = access.is_on_host || queue == nullptr;
        return {{access.begin, access.begin + access.size},
                copies_.memory_of(is_on_host ? nullptr : &queue->device()),
                access.writes};
    }

    Result<void*> SharedBuffer::try_place(const QueueDevice* device)
    {
        const std::scoped_lock lock(mutex_);
        return copies_.place(copies_.memory_of(device));
    }

    Status SharedBuffer::bring(ByteRange bytes, MemoryId memory, SharedQueue* queue,
                               std::vector<AccessUser>& replaced)
    {
        if (!is_device_memory(memory))
        {
            return bring_to_host(bytes, replaced);
        }
        // What only another device holds comes by way of the host.
        for (const Missing& missing : regions_.missing(bytes, memory))
        {
            const Status brought = is_device_memory(missing.source)
                                       ? bring_to_host(missing.bytes, replaced)
                                       : Status::Ok;
            if (brought != Status::Ok)
            {
                return brought;
            }
        }
        for (const Missing& missing : regions_.missing(bytes, memory))
        {
            const Status brought = transfer(missing, memory, queue, replaced);
            if (brought != Status::Ok)
            {
                return brought;
            }
        }
        return Status::Ok;
    }

    Status SharedBuffer::bring_to_host(ByteRange bytes, std::vector<AccessUser>& replaced)
    {
        for (const Missing& missing : regions_.missing(bytes, K_HOST_MEMORY))
        {
            const Status brought = transfer(missing, K_HOST_MEMORY, nullptr, replaced);
            if (brought != Status::Ok)
            {
                return brought;
            }
        }
        return Status::Ok;
    }

    Status SharedBuffer::transfer(const Missing& missing, MemoryId memory, SharedQueue* queue,
                                  std::vector<AccessUser>& replaced)
    {
        const Result<void*> placed = copies_.place(memory);
        if (!placed)
        {
            return placed.status();
        }
        regions_.make_room(missing.bytes, replaced);
        const Runtime::CopyCommand copy{
            static_cast<std::byte*>(placed.value()) + missing.bytes.begin,
            static_cast<const std::byte*>(copies_.find(missing.source)) + missing.bytes.begin,
            missing.bytes.size()};
        const bool is_to_device = is_device_memory(memory);
        if (!is_to_device && !is_device_memory(missing.source))
        {
            // Nobody has written these bytes yet, so nobody uses the host's copy of them.
            std::memcpy(copy.destination, copy.source, copy.size);
            regions_.enter_copy(missing.bytes, memory, std::nullopt);
            return Status::Ok;
        }
        EarlierUsers behind;
        for (const AccessUser& user : missing.behind)
        {
            behind.add(user);
        }
        const Dependencies& dependencies = behind.list_with({});
        // Data leaves a device by a queue of that device, which its last writer names.
        SharedQueue& carrier = is_to_device ? *queue : *missing.behind.back().queue();
        EventTicket ticket;
        const Status given = is_to_device ? carrier.issue(copy, dependencies, ticket)
                                          : carrier.issue_beside(copy, dependencies, ticket);
        if (given == Status::Ok)
        {
            regions_.enter_copy(missing.bytes, memory, AccessUser(carrier, ticket));
        }
        return given;
    }

    void SharedBuffer::list_all(EarlierUsers& users)
    {
        regions_.visit_all(
            [&users](const AccessUser& user)
            {
                users.add(user);
            });
    }
} // namespace SushiSYCL::Api
