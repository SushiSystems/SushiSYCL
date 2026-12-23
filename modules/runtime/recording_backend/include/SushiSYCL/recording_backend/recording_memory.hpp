/**************************************************************************/
/* recording_memory.hpp                                                   */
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
 * @file recording_memory.hpp
 * @brief Declares memory of the process that runs out when its recording says so.
 * @author Mustafa Garip
 * @see modules/runtime/recording_backend/README.md
 */

#pragma once

#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

#include <SushiSYCL/backend_interface/memory.hpp>
#include <SushiSYCL/recording_backend/recording.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::RecordingBackend
{
    /// @brief Allocates bytes of the process and knows which are still allocated; any thread may
    /// call it.
    class RecordingMemory final : public Runtime::Memory
    {
        public:
            /// @brief Asks @p recording, which outlives the memory, how much there is.
            explicit RecordingMemory(const Recording& recording) noexcept;

            [[nodiscard]] Result<void*> allocate(Runtime::MemoryKind kind, std::size_t size,
                                                 std::size_t alignment) override;
            Status release(void* pointer) override;
            [[nodiscard]] std::optional<Runtime::PointerInfo>
            describe(const void* pointer) const override;

            /// @brief Returns the count of the allocations not released yet.
            [[nodiscard]] std::size_t live() const noexcept;

        private:
            /// @brief Holds one allocation.
            struct Allocation
            {
                    std::unique_ptr<std::byte[]> room; /**< Holds the memory. */
                    std::byte* bytes;                  /**< Points to the first aligned byte. */
                    std::size_t size;                  /**< Counts the bytes from there on. */
                    Runtime::MemoryKind kind;          /**< Says who reaches it. */
            };

            const Recording& recording_;
            mutable std::mutex mutex_;
            std::vector<Allocation> allocations_;
    };
} // namespace SushiSYCL::RecordingBackend
