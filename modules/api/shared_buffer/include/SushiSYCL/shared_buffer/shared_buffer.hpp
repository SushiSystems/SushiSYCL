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
#include <mutex>
#include <vector>

#include <SushiSYCL/buffer_requests/buffer_access.hpp>
#include <SushiSYCL/buffer_requests/buffer_request.hpp>
#include <SushiSYCL/shared_buffer/access_user.hpp>
#include <SushiSYCL/shared_buffer/buffer_copies.hpp>
#include <SushiSYCL/shared_buffer/earlier_users.hpp>
#include <SushiSYCL/shared_buffer/final_data.hpp>
#include <SushiSYCL/shared_buffer/region_access.hpp>
#include <SushiSYCL/shared_buffer/region_map.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    struct QueueDevice;
    class RetiredBuffers;

    /**
     * @brief Shares the data of one buffer between commands, devices and the host.
     *
     * Any thread may call it. The one who creates it holds the first share; the last one to give its
     * share back hands the buffer to the retired ones, which let its commands finish.
     */
    class SharedBuffer final
    {
        public:
            /// @brief Creates the buffer @p request describes; the callbacks belong to it once it has
            /// been created.
            /// @param retired Takes the buffer over at its end and outlives it.
            SharedBuffer(const BufferRequest& request, RetiredBuffers& retired);

            SharedBuffer(const SharedBuffer&) = delete;
            SharedBuffer& operator=(const SharedBuffer&) = delete;
            SharedBuffer(SharedBuffer&&) = delete;
            SharedBuffer& operator=(SharedBuffer&&) = delete;

            /// @brief Frees the copies.
            /// @pre is_unused()
            ~SharedBuffer() = default;

            /// @brief Takes a share.
            void retain() noexcept;

            /// @brief Gives a share back.
            void release() noexcept;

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
             * @brief Hands over the final data and waits for commands that use the program's memory.
             *
             * @return `Status::SelfWait` when one of them is behind the host task that calls.
             * @pre No further command gets the buffer.
             */
            [[nodiscard]] Status end();

            /// @brief Returns whether every command that uses the buffer has ended.
            [[nodiscard]] bool is_unused();

            /// @brief Returns whether a command that uses the buffer waits for the host.
            [[nodiscard]] bool is_held();

            /// @brief Blocks the calling thread until every command that uses the buffer has ended.
            void wait_until_unused();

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
            void list_all(EarlierUsers& users);

            RetiredBuffers& retired_;
            ByteRange all_;
            bool is_memory_lent_;
            std::atomic<std::uint32_t> shares_{1};
            std::mutex mutex_;
            BufferCopies copies_;
            RegionMap<AccessUser> regions_;
            FinalData final_data_;
            bool was_written_ = false;
    };
} // namespace SushiSYCL::Api
