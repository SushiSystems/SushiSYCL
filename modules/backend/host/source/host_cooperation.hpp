/**************************************************************************/
/* host_cooperation.hpp                                                   */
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
 * @file host_cooperation.hpp
 * @brief Declares the launches of the CPU whose work-groups wait for each other.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/group_progress/cooperative_launch.hpp>

#include "resident_groups.hpp"

namespace SushiSYCL::HostBackend
{
    /// @brief Gives a host stream launches whose groups each have a thread.
    class HostCooperation final : public Runtime::CooperativeLaunchCapability
    {
        public:
            /// @brief Runs the groups on @p residents.
            explicit HostCooperation(ResidentGroups& residents) noexcept;

            [[nodiscard]] Result<std::uint64_t>
            most_groups(const Runtime::KernelLaunch& launch) override;
            Status launch(Runtime::Stream& stream, const Runtime::KernelLaunch& launch) override;

        private:
            ResidentGroups& residents_;
    };
} // namespace SushiSYCL::HostBackend
