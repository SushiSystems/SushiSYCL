/**************************************************************************/
/* host_device.hpp                                                        */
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
 * @file host_device.hpp
 * @brief Declares the CPU as a device.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>

#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/cpu_info/cpu_info.hpp>
#include <SushiSYCL/device_info/device_facts.hpp>

namespace SushiSYCL::HostBackend
{
    /// @brief Answers what the CPU is and opens it with one worker per hardware thread.
    class HostDevice final : public Runtime::Device
    {
        public:
            /// @brief Describes the CPU @p cpu.
            explicit HostDevice(const CpuInfo& cpu);

            [[nodiscard]] std::optional<Runtime::DeviceValue>
            query(std::string_view name) const override;
            [[nodiscard]] Result<std::unique_ptr<Runtime::Context>> open_context() override;

        private:
            std::uint32_t worker_count_;
            std::uint64_t largest_allocation_;
            Runtime::DeviceFacts facts_;
    };
} // namespace SushiSYCL::HostBackend
