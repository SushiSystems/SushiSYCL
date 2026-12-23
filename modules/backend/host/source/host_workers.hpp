/**************************************************************************/
/* host_workers.hpp                                                       */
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
 * @file host_workers.hpp
 * @brief Declares the threads of a host context and what each keeps between commands.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include <SushiSYCL/work_group_runner/work_group_runner.hpp>
#include <SushiSYCL/worker_pool/worker_pool.hpp>

namespace SushiSYCL::HostBackend
{
    /// @brief Owns the threads every stream of a context shares.
    class HostWorkers final
    {
        public:
            /// @brief Starts @p count threads.
            /// @throws std::system_error The system starts no more threads.
            explicit HostWorkers(std::uint32_t count);

            /// @brief Returns the threads.
            [[nodiscard]] WorkerPool& pool() noexcept;

            /// @brief Returns what runs work-groups on the thread @p thread, which alone uses it.
            [[nodiscard]] WorkGroupRunner& group_runner(std::uint32_t thread) noexcept;

        private:
            // The threads end first, since they use the runners.
            std::vector<std::unique_ptr<WorkGroupRunner>> group_runners_;
            WorkerPool pool_;
    };

    /// @brief Is the thread that runs a lane's commands, with those that can help it.
    struct HostWorker
    {
            WorkerPool::Worker& thread; /**< Runs the commands and hands out their chunks. */
            HostWorkers& workers;       /**< Holds what each thread keeps. */
    };
} // namespace SushiSYCL::HostBackend
