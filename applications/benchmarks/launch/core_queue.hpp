/**************************************************************************/
/* core_queue.hpp                                                         */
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
 * @file core_queue.hpp
 * @brief Declares a queue of the runtime without what a SYCL queue adds to it.
 * @author Mustafa Garip
 * @see applications/benchmarks/launch/README.md
 */

#pragma once

#include <cstddef>
#include <memory>

#include <SushiSYCL/commands/is_commands.hpp>
#include <SushiSYCL/commands/launch_request.hpp>
#include <SushiSYCL/status/status.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        class queue;
    } // namespace sushisycl_v0
} // namespace sycl

namespace LaunchBenchmark
{
    /// @brief Gives kernels to one in-order queue of the runtime, with no lock and no event.
    class CoreQueue
    {
        public:
            /**
             * @brief Opens a queue of its own on the device of @p queue.
             * @return Null when the device gives no stream.
             */
            [[nodiscard]] static std::unique_ptr<CoreQueue> open(const sycl::queue& queue);

            virtual ~CoreQueue() = default;

            /// @brief Launches the kernel of @p request.
            /// @pre A SYCL queue has launched it on the device before, which found its code.
            virtual SushiSYCL::Status launch(const SushiSYCL::LaunchRequest& request) = 0;

            /// @brief Writes @p element @p count times.
            virtual SushiSYCL::Status set(void* destination, SushiSYCL::SetElement element,
                                          std::size_t count) = 0;

            /// @brief Blocks the calling thread until every command so far has ended.
            [[nodiscard]] virtual SushiSYCL::Status wait() = 0;
    };
} // namespace LaunchBenchmark
