/**************************************************************************/
/* allocation_table.hpp                                                   */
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
 * @file allocation_table.hpp
 * @brief Remembers the USM allocations of a context and finds the one a pointer points into.
 * @author Mustafa Garip
 * @see modules/backend/allocation_table/README.md
 */

#pragma once

#include <cstddef>
#include <functional>
#include <iterator>
#include <map>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <utility>

#include <SushiSYCL/backend_interface/memory.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Holds the allocations of one context by address; any thread may call it.
     *
     * @tparam Block What the backend frees the memory with; it is movable.
     */
    template <typename Block>
    class AllocationTable final
    {
        public:
            /// @brief Holds one allocation.
            struct Entry
            {
                    Block block;      /**< Frees the memory. */
                    std::size_t size; /**< Counts the bytes asked for. */
                    MemoryKind kind;  /**< Is the kind asked for. */
            };

            /**
             * @brief Adds the allocation that starts at @p pointer.
             *
             * @throws std::bad_alloc The host has no memory for the entry; @p entry is unchanged.
             */
            void add(const void* pointer, Entry&& entry)
            {
                const std::unique_lock lock(mutex_);
                entries_.try_emplace(pointer, std::move(entry));
            }

            /// @brief Takes the allocation that starts at @p pointer out, or returns nothing
            /// without one.
            [[nodiscard]] std::optional<Entry> take(const void* pointer)
            {
                const std::unique_lock lock(mutex_);
                const auto found = entries_.find(pointer);
                if (found == entries_.end())
                {
                    return std::nullopt;
                }
                std::optional<Entry> entry(std::move(found->second));
                entries_.erase(found);
                return entry;
            }

            /// @brief Takes any one allocation out, or returns nothing from an empty table.
            [[nodiscard]] std::optional<Entry> take_any()
            {
                const std::unique_lock lock(mutex_);
                if (entries_.empty())
                {
                    return std::nullopt;
                }
                std::optional<Entry> entry(std::move(entries_.begin()->second));
                entries_.erase(entries_.begin());
                return entry;
            }

            /// @brief Returns the allocation @p pointer points into, or nothing outside every one.
            [[nodiscard]] std::optional<PointerInfo> find(const void* pointer) const
            {
                const std::shared_lock lock(mutex_);
                const auto after = entries_.upper_bound(pointer);
                if (after == entries_.begin())
                {
                    return std::nullopt;
                }
                const auto& [base, entry] = *std::prev(after);
                const auto offset =
                    static_cast<const std::byte*>(pointer) - static_cast<const std::byte*>(base);
                if (pointer != base && static_cast<std::size_t>(offset) >= entry.size)
                {
                    return std::nullopt;
                }
                return PointerInfo{entry.kind, base, entry.size};
            }

        private:
            mutable std::shared_mutex mutex_;
            std::map<const void*, Entry, std::less<>> entries_;
    };
} // namespace SushiSYCL::Runtime
