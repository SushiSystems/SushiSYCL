/**************************************************************************/
/* shared_buffer.hpp                                                      */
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
 * @file shared_buffer.hpp
 * @brief Shares the data of one buffer between commands, devices and the host.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

#include <SushiSYCL/buffer_requests/buffer_access.hpp>
#include <SushiSYCL/buffer_requests/buffer_request.hpp>
#include <SushiSYCL/shared_buffer/access_user.hpp>
#include <SushiSYCL/shared_buffer/buffer_copies.hpp>
#include <SushiSYCL/shared_buffer/earlier_users.hpp>
#include <SushiSYCL/shared_buffer/final_data.hpp>
#include <SushiSYCL/shared_buffer/guarded_data.hpp>
#include <SushiSYCL/shared_buffer/mutex_use.hpp>
#include <SushiSYCL/shared_buffer/region_access.hpp>
#include <SushiSYCL/shared_buffer/region_map.hpp>
#include <SushiSYCL/shared_queue/drainable.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    struct QueueDevice;
    class RetiredObjects;

    /**
     * @brief Shares the data of one buffer between commands, devices and the host.
     *
     * Any thread may call it. The one who creates it holds the first share; the last one to give its
     * share back hands the buffer to the retired ones, which let its commands finish.
     */
    class SharedBuffer final : public Drainable, public GuardedData
    {
        public:
            /// @brief Creates the buffer @p request describes; the callbacks belong to it once it has
            /// been created.
            /// @param retired Takes the buffer over at its end and outlives it.
            /// @param keeper Holds the mutex that guards the data, or is null.
            SharedBuffer(const BufferRequest& request, RetiredObjects& retired,
                         std::shared_ptr<MutexKeeper> keeper = nullptr);

            SharedBuffer(const SharedBuffer&) = delete;
            SharedBuffer& operator=(const SharedBuffer&) = delete;
            SharedBuffer(SharedBuffer&&) = delete;
            SharedBuffer& operator=(SharedBuffer&&) = delete;

            /// @brief Waits for the commands that use the buffer and frees the copies.
            /// @pre `end` was called, if a mutex guards the data.
            ~SharedBuffer() override;

            /// @brief Takes a share.
            void retain() noexcept;

            /// @brief Gives a share back.
            void release() noexcept;

            /// @brief Waits until the mutex that guards the data is locked, if there is one, and
            /// keeps it so while the result lives.
            /// @pre The calling thread holds no lock of a buffer.
            [[nodiscard]] MutexUse begin_use() const;

            /// @brief Keeps other threads from using the buffer.
            void lock();

            /// @brief Lets other threads use the buffer again.
            void unlock() noexcept;

            /// @brief Returns where @p device, or the host for null, uses the buffer, and allocates
            /// that copy at its first use.
            [[nodiscard]] Result<void*> place(const QueueDevice* device);

            /**
             * @brief Brings the data of @p access where it is needed and lists whom it waits for.
             *
             * @param queue Gets the command that has the access, or is null for the host.
             * @param replaced Gets users that are let go of, and outlives the lock.
             * @pre The calling thread holds the lock, and `place` was called for the same memory.
             */
            [[nodiscard]] Status prepare(const BufferAccess& access, SharedQueue* queue,
                                         EarlierUsers& earlier, std::vector<AccessUser>& replaced);

            /// @brief Notes that @p user has the access @p access.
            /// @pre The lock has been held since `prepare` was called with the same arguments.
            void enter(const BufferAccess& access, const SharedQueue* queue, const AccessUser& user,
                       std::vector<AccessUser>& replaced);

            /// @brief Exchanges @p final_data with what takes the data at the end.
            void swap_final_data(FinalData& final_data);

            /// @brief Says whether the data goes anywhere at the end.
            void enable_final_data(bool is_enabled);

            /**
             * @brief Hands over the final data and waits for commands that use the program's memory
             *        or its mutex.
             *
             * @return `Status::SelfWait` when one of them is behind the host task that calls.
             * @pre No further command gets the buffer.
             */
            [[nodiscard]] Status end();

            [[nodiscard]] DrainState drain_state() override;

            void list_users(EarlierUsers& users) override;

            void hand_over() override;

        private:
            using Missing = MissingBytes<AccessUser>;

            /// @brief Returns the access of the region map that @p access is for @p queue.
            [[nodiscard]] RegionAccess region_access_of(const BufferAccess& access,
                                                        const SharedQueue* queue);

            /// @brief Returns where @p device uses the buffer, or a failure to allocate.
            [[nodiscard]] Result<void*> try_place(const QueueDevice* device);

            /// @brief Makes the copy of @p bytes in @p memory current with commands of @p queue; the
            /// host needs none.
            [[nodiscard]] Status bring(ByteRange bytes, MemoryId memory, SharedQueue* queue,
                                       std::vector<AccessUser>& replaced);

            /// @brief Copies what the host lacks of @p bytes there.
            [[nodiscard]] Status bring_to_host(ByteRange bytes, std::vector<AccessUser>& replaced);

            /// @brief Copies the bytes of @p missing from where they are to @p memory.
            [[nodiscard]] Status transfer(const Missing& missing, MemoryId memory,
                                          SharedQueue* queue, std::vector<AccessUser>& replaced);

            /// @brief Lists every user of the buffer in @p users.
            /// @pre The lock is held.
            void list_all(EarlierUsers& users);

            /// @brief Returns whether commands or data of the buffer are left to wait for.
            [[nodiscard]] bool has_work_left();

            /// @brief Returns whether the memory of the program lacks a use since the last call.
            [[nodiscard]] bool take_news();

            /// @brief Does what `end` says while the mutex is locked.
            [[nodiscard]] Status finish();

            RetiredObjects& retired_;
            ByteRange all_;
            bool is_memory_lent_;
            bool has_host_data_;
            std::atomic<std::uint32_t> shares_{1};
            std::mutex mutex_;
            BufferCopies copies_;
            RegionMap<AccessUser> regions_;
            FinalData final_data_;
            std::shared_ptr<MutexKeeper> keeper_;
            bool was_written_ = false;
            // Says whether somebody has used the data since it was last handed over.
            bool was_used_ = false;
    };
} // namespace SushiSYCL::Api
