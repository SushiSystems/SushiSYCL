/**************************************************************************/
/* group_context.hpp                                                      */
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
 * @file group_context.hpp
 * @brief Declares what a running work-group shares with the backend that runs it.
 * @author Mustafa Garip
 * @see modules/device/target_host/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/target_contract/group_scope.hpp>

namespace SushiSYCL::TargetHost
{
    /// @brief Counts the consecutive work-items of a sub-group; the last one may hold fewer.
    inline constexpr std::uint32_t K_SUB_GROUP_SIZE = 32;

    /// @brief Is what a running work-item asks of the backend that runs its group.
    class GroupServices
    {
        public:
            GroupServices(const GroupServices&) = delete;
            GroupServices& operator=(const GroupServices&) = delete;

            /// @brief Suspends the running work-item until all of @p scope have called this.
            /// @return True for the last one, which goes on before the others do.
            [[nodiscard]] virtual bool wait(GroupScope scope) noexcept = 0;

            /**
             * @brief Returns @p size bytes that the work-items of @p scope share.
             *
             * What is written before the next wait for @p scope can be read until the one after it.
             */
            [[nodiscard]] virtual void* exchange_slots(GroupScope scope,
                                                       std::size_t size) noexcept = 0;

            /// @brief Returns the memory the group shares for the call with the number @p call.
            [[nodiscard]] virtual void* static_local(std::uint32_t call, std::size_t size,
                                                     std::size_t alignment) noexcept = 0;

            /// @brief Ends the program because the host device cannot do @p operation.
            [[noreturn]] virtual void refuse(const char* operation) noexcept = 0;

        protected:
            GroupServices() = default;
            ~GroupServices() = default;
    };

    /**
     * @brief Holds the work-group a thread runs.
     *
     * The backend owns it and runs one work-item at a time, so nothing in it needs a lock.
     */
    struct GroupContext
    {
            GroupServices* services = nullptr; /**< Reaches the backend. */
            std::uint64_t group[3] = {};       /**< Holds the indices of the group. */
            std::uint64_t local_range[3] = {}; /**< Counts the work-items per dimension. */
            std::uint64_t item_count = 0;      /**< Counts the work-items. */
            std::uint64_t started = 0;         /**< Counts those that have started, in order. */
            std::uint64_t waiting = 0;         /**< Counts those that are suspended. */
            std::uint64_t current = 0;         /**< Numbers the one that runs. */
            std::uint32_t static_calls = 0;    /**< Counts its calls for static local memory. */
            void* dynamic_local = nullptr;     /**< Points to the memory the launch asked for. */
    };

    /// @brief Points to the group whose work-item the calling thread runs.
    inline thread_local GroupContext* running_group = nullptr;
} // namespace SushiSYCL::TargetHost
