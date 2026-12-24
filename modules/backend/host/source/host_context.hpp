/**************************************************************************/
/* host_context.hpp                                                       */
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
 * @file host_context.hpp
 * @brief Declares the workers and the memory the host device's streams share.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#pragma once

#include <cstdint>
#include <memory>
#include <string_view>

#include <SushiSYCL/backend_interface/context.hpp>

#include "host_cooperation.hpp"
#include "host_kernel_loader.hpp"
#include "host_memory.hpp"
#include "host_workers.hpp"
#include "resident_groups.hpp"

namespace SushiSYCL::HostBackend
{
    /// @brief Holds one pool of workers for every stream it creates.
    class HostContext final : public Runtime::Context
    {
        public:
            /**
             * @brief Starts @p worker_count workers.
             *
             * @param largest_allocation The most bytes one allocation of USM may hold.
             * @throws std::system_error The system starts no more threads.
             */
            HostContext(std::uint32_t worker_count, std::uint64_t largest_allocation);

            [[nodiscard]] Result<std::unique_ptr<Runtime::Stream>> create_stream() override;
            [[nodiscard]] Result<std::unique_ptr<Runtime::Marker>>
            create_marker(Runtime::MarkerTiming timing) override;
            [[nodiscard]] Runtime::Memory& memory() noexcept override;
            [[nodiscard]] Runtime::KernelLoader& kernels() noexcept override;

        private:
            [[nodiscard]] void* find_capability(std::string_view name) noexcept override;

            HostMemory memory_;
            HostKernelLoader kernels_;
            ResidentGroups residents_;
            HostCooperation cooperation_;
            // Its threads end first, since the commands they run use the other members.
            HostWorkers workers_;
    };
} // namespace SushiSYCL::HostBackend
