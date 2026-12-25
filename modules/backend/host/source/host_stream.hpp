/**************************************************************************/
/* host_stream.hpp                                                        */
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
 * @file host_stream.hpp
 * @brief Declares a stream of the host device.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#pragma once

#include <cstddef>
#include <memory>

#include <SushiSYCL/backend_interface/own_object.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>

#include "command_lane.hpp"
#include "host_workers.hpp"

namespace SushiSYCL::HostBackend
{
    class ResidentGroups;

    /// @brief Hands commands to the workers of a context and returns at once.
    class HostStream final : public Runtime::OwnObject<HostStream, Runtime::Stream>
    {
        public:
            /// @brief Creates an empty stream over @p workers, which outlive it.
            explicit HostStream(HostWorkers& workers);

            HostStream(const HostStream&) = delete;
            HostStream& operator=(const HostStream&) = delete;
            HostStream(HostStream&&) = delete;
            HostStream& operator=(HostStream&&) = delete;
            ~HostStream() override;

            Status launch(const Runtime::KernelLaunch& launch) override;
            Status copy(void* destination, const void* source, std::size_t size) override;
            Status copy_strided(const Runtime::StridedCopy& copy) override;
            Status set(void* destination, Runtime::SetPattern pattern, std::size_t count) override;
            Status wait_for(const Runtime::Marker& marker) override;
            Status record(Runtime::Marker& marker) override;
            Status synchronise() override;

            /// @brief Gives @p launch, whose groups @p residents runs at once.
            /// @pre @p launch has work-groups, and @p residents have started and outlive the stream.
            Status launch_together(const Runtime::KernelLaunch& launch, ResidentGroups& residents);

        private:
            std::shared_ptr<CommandLane> lane_;
    };
} // namespace SushiSYCL::HostBackend
