/**************************************************************************/
/* runtime.hpp                                                            */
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
 * @file runtime.hpp
 * @brief Declares the runtime, which composes the backends and their devices.
 * @author Mustafa Garip
 * @see modules/runtime/runtime_root/README.md
 */

#pragma once

#include <memory>
#include <mutex>
#include <span>
#include <string>
#include <vector>

#include <SushiSYCL/backend_interface/backend.hpp>
#include <SushiSYCL/host_tasks/host_tasks.hpp>
#include <SushiSYCL/kernel_registry/kernel_names.hpp>
#include <SushiSYCL/kernel_registry/kernel_registry.hpp>
#include <SushiSYCL/plugin_loader/backend_source.hpp>
#include <SushiSYCL/runtime_root/runtime_device.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Runtime
{
    class DeviceFilter;

    /// @brief Describes a platform with at least one device the program sees.
    struct RuntimePlatform
    {
            const Backend* backend; /**< Points to the backend that found it. */
            std::string name;       /**< Names the platform. */
            std::string vendor;     /**< Names its maker. */
            std::string version;    /**< Holds the version of its driver. */
    };

    /**
     * @brief Holds the backends and the devices of one process.
     *
     * The constructor loads nothing. The first call that asks for a device loads the backends and
     * lists the devices, and the list never changes afterwards. Any thread may call it.
     */
    class Runtime final
    {
        public:
            /**
             * @brief Prepares a runtime over the backends of @p source.
             *
             * @param device_filter The devices the program sees, as `DeviceFilter::parse` reads them.
             */
            Runtime(std::unique_ptr<BackendSource> source, std::string device_filter);

            /// @brief Returns the devices the program sees; position `i` holds the device at `i`.
            [[nodiscard]] std::span<const std::unique_ptr<RuntimeDevice>> devices();

            /// @brief Returns the platforms of those devices.
            [[nodiscard]] std::span<const RuntimePlatform> platforms();

            /// @brief Returns the device a program gets when it names none, or `Status::NoDevice`.
            [[nodiscard]] Result<RuntimeDevice*> default_device();

            /// @brief Returns the table that finds the code of a kernel; it loads no backend.
            [[nodiscard]] KernelRegistry& kernels() noexcept;

            /// @brief Returns the list that finds a kernel by its name; it loads no backend.
            [[nodiscard]] KernelNames& kernel_names() noexcept;

            /// @brief Returns what runs the host tasks of every queue; it has no thread before the
            /// first of them.
            [[nodiscard]] HostTasks& host_tasks() noexcept;

        private:
            /// @brief Loads the backends and lists the devices once.
            void load_once();

            /// @brief Lists the devices of @p backend the filter admits.
            void list_devices(Backend& backend, const DeviceFilter& filter);

            std::unique_ptr<BackendSource> source_;
            std::string device_filter_;
            std::once_flag loaded_;
            // Members end in reverse order, so a device goes before the backend that found it.
            std::vector<std::unique_ptr<Backend>> backends_;
            std::vector<RuntimePlatform> platforms_;
            std::vector<std::unique_ptr<RuntimeDevice>> devices_;
            KernelRegistry kernels_;
            KernelNames kernel_names_;
            HostTasks host_tasks_;
    };
} // namespace SushiSYCL::Runtime
