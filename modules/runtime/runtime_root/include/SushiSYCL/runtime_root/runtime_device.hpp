/**************************************************************************/
/* runtime_device.hpp                                                     */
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
 * @file runtime_device.hpp
 * @brief Declares a device as the runtime lists it.
 * @author Mustafa Garip
 * @see modules/runtime/runtime_root/README.md
 */

#pragma once

#include <cstddef>
#include <memory>
#include <mutex>

#include <SushiSYCL/backend_interface/backend.hpp>
#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/device_info/device_kind.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Holds one device, its place in the runtime's list and its one context.
    class RuntimeDevice final
    {
        public:
            /**
             * @brief Lists @p device.
             *
             * @param backend The backend that found it, which outlives this object.
             * @param platform Its platform's position in the runtime's list.
             * @param position Its own position in the runtime's list.
             */
            RuntimeDevice(const Backend& backend, std::size_t platform, std::size_t position,
                          DeviceKind kind, std::unique_ptr<Device> device) noexcept;

            /// @brief Returns the backend that found the device.
            [[nodiscard]] const Backend& backend() const noexcept;

            /// @brief Returns the position of the device's platform in the runtime's list.
            [[nodiscard]] std::size_t platform() const noexcept;

            /// @brief Returns the position of the device in the runtime's list.
            [[nodiscard]] std::size_t position() const noexcept;

            /// @brief Returns what kind of processor the device is.
            [[nodiscard]] DeviceKind kind() const noexcept;

            /// @brief Returns the device.
            [[nodiscard]] const Device& device() const noexcept;

            /// @brief Returns the context of the device, which the first successful call opens; any
            /// thread may call it.
            [[nodiscard]] Result<Context*> context();

        private:
            const Backend* backend_;
            std::size_t platform_;
            std::size_t position_;
            DeviceKind kind_;
            std::unique_ptr<Device> device_;
            std::mutex context_mutex_;
            std::unique_ptr<Context> context_;
    };
} // namespace SushiSYCL::Runtime
