/**************************************************************************/
/* host_memory.hpp                                                        */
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
 * @file host_memory.hpp
 * @brief Declares the host device's USM, which is ordinary memory of the process.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <shared_mutex>

#include <SushiSYCL/backend_interface/memory.hpp>

namespace SushiSYCL::HostBackend
{
    /// @brief Allocates all three kinds of USM alike and remembers each allocation.
    class HostMemory final : public Runtime::Memory
    {
        public:
            /// @brief Holds the alignment of an allocation that asks for less.
            static constexpr std::size_t K_MINIMUM_ALIGNMENT = 64;

            /// @brief Refuses an allocation of more than @p largest_allocation bytes.
            explicit HostMemory(std::uint64_t largest_allocation) noexcept;

            [[nodiscard]] Result<void*> allocate(Runtime::MemoryKind kind, std::size_t size,
                                                 std::size_t alignment) override;
            Status release(void* pointer) override;
            [[nodiscard]] std::optional<Runtime::PointerInfo>
            describe(const void* pointer) const override;

        private:
            /// @brief Frees memory that was allocated with an alignment.
            struct AlignedDelete
            {
                    std::size_t alignment; /**< Is the alignment it was allocated with. */

                    /// @brief Frees @p memory.
                    void operator()(void* memory) const noexcept;
            };

            /// @brief Holds one allocation.
            struct Allocation
            {
                    std::unique_ptr<void, AlignedDelete> memory; /**< Owns the bytes. */
                    std::size_t size;                            /**< Counts the bytes asked for. */
                    Runtime::MemoryKind kind;                    /**< Is the kind asked for. */
            };

            std::uint64_t largest_allocation_;
            mutable std::shared_mutex mutex_;
            std::map<const void*, Allocation, std::less<>> allocations_;
    };
} // namespace SushiSYCL::HostBackend
