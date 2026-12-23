/**************************************************************************/
/* local_memory.hpp                                                       */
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
 * @file local_memory.hpp
 * @brief Declares the memory a work-group shares and the next one takes over.
 * @author Mustafa Garip
 * @see modules/backend/work_group_runner/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <vector>

namespace SushiSYCL::HostBackend
{
    /// @brief Holds aligned bytes that grow and never shrink.
    class LocalBlock final
    {
        public:
            /// @brief Returns at least @p size bytes; a block that grew has lost what it held.
            /// @throws std::bad_alloc There is no memory for them.
            void* reserve(std::size_t size);

            /// @brief Returns the bytes, or null before the first ones are reserved.
            [[nodiscard]] std::byte* bytes() const noexcept;

            /// @brief Returns how many bytes there are.
            [[nodiscard]] std::size_t size() const noexcept;

        private:
            /// @brief Frees bytes aligned to `K_DYNAMIC_LOCAL_ALIGNMENT`.
            struct Delete
            {
                    /// @brief Frees @p bytes.
                    void operator()(std::byte* bytes) const noexcept;
            };

            std::unique_ptr<std::byte, Delete> bytes_;
            std::size_t size_ = 0;
    };

    /// @brief Gives a group one piece of memory per call its kernel makes.
    class StaticLocalMemory final
    {
        public:
            /**
             * @brief Returns the piece of the call @p call, made when the first work-item asks.
             *
             * @pre @p alignment is a power of two, and the calls before this one were made.
             * @throws std::bad_alloc There is no memory for it.
             */
            [[nodiscard]] void* piece(std::uint32_t call, std::size_t size, std::size_t alignment);

            /// @brief Forgets the pieces and keeps their memory for the next group.
            void clear() noexcept;

        private:
            /// @brief Counts the bytes of a block that a small piece opens.
            static constexpr std::size_t K_BLOCK_BYTES = 65536;

            /// @brief Holds one block and how much of it is given away.
            struct Block
            {
                    LocalBlock memory;     /**< Owns the bytes. */
                    std::size_t given = 0; /**< Counts those given away. */
            };

            std::vector<Block> blocks_;
            std::vector<void*> pieces_;
            std::size_t open_block_ = 0;
    };
} // namespace SushiSYCL::HostBackend
