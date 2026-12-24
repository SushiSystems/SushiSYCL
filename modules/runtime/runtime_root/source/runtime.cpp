/**************************************************************************/
/* runtime.cpp                                                            */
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
 * @file runtime.cpp
 * @brief Defines the loading of the backends and the list of devices.
 * @author Mustafa Garip
 * @see modules/runtime/runtime_root/README.md
 */

#include <SushiSYCL/runtime_root/runtime.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <thread>
#include <utility>

#include <SushiSYCL/device_info/core_queries.hpp>
#include <SushiSYCL/device_selection/default_device.hpp>
#include <SushiSYCL/device_selection/device_filter.hpp>
#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/status/status_name.hpp>

#include "runtime_root_log_category.hpp"

namespace SushiSYCL::Runtime
{
    namespace
    {
        /// @brief Returns how many host tasks may run at a time. Most of them wait for something,
        /// so there may be more than the host has hardware threads.
        std::uint32_t most_host_threads() noexcept
        {
            return 4 * std::max(1U, std::thread::hardware_concurrency());
        }
    } // namespace

    Runtime::Runtime(std::unique_ptr<BackendSource> source, std::string device_filter)
        : source_(std::move(source)),
          device_filter_(std::move(device_filter)),
          host_tasks_(most_host_threads())
    {
    }

    std::span<const std::unique_ptr<RuntimeDevice>> Runtime::devices()
    {
        load_once();
        return devices_;
    }

    std::span<const RuntimePlatform> Runtime::platforms()
    {
        load_once();
        return platforms_;
    }

    Result<RuntimeDevice*> Runtime::default_device()
    {
        load_once();
        std::vector<DeviceKind> kinds;
        kinds.reserve(devices_.size());
        for (const std::unique_ptr<RuntimeDevice>& device : devices_)
        {
            kinds.push_back(device->kind());
        }
        const std::optional<std::size_t> chosen = SushiSYCL::Runtime::default_device(kinds);
        if (!chosen)
        {
            return Status::NoDevice;
        }
        return devices_[*chosen].get();
    }

    KernelRegistry& Runtime::kernels() noexcept
    {
        return kernels_;
    }

    KernelNames& Runtime::kernel_names() noexcept
    {
        return kernel_names_;
    }

    HostTasks& Runtime::host_tasks() noexcept
    {
        return host_tasks_;
    }

    void Runtime::load_once()
    {
        std::call_once(loaded_,
                       [this]
                       {
                           // An earlier call that ran out of memory may have listed a part.
                           devices_.clear();
                           platforms_.clear();
                           backends_ = source_->load();
                           const DeviceFilter filter = DeviceFilter::parse(device_filter_);
                           for (const LoadedBackend& loaded : backends_)
                           {
                               // Asking a driver for its devices starts it, which takes long.
                               if (filter.admits_backend(loaded.backend().name()))
                               {
                                   list_devices(loaded.backend(), filter);
                               }
                           }
                           if (devices_.empty())
                           {
                               SY_LOG_WARN(
                                   K_RUNTIME_ROOT_LOG_CATEGORY,
                                   "{} backends and the device filter '{}' leave no device; "
                                   "every request for one fails",
                                   backends_.size(), device_filter_);
                           }
                       });
    }

    void Runtime::list_devices(Backend& backend, const DeviceFilter& filter)
    {
        std::uint32_t index = 0;
        for (Platform& platform : backend.find_platforms())
        {
            const std::size_t platform_position = platforms_.size();
            const std::size_t devices_before = devices_.size();
            for (std::unique_ptr<Device>& device : platform.devices)
            {
                const std::uint32_t number = index++;
                if (!filter.admits(backend.name(), number))
                {
                    continue;
                }
                const Result<DeviceKind> kind = ask(*device, K_DEVICE_KIND);
                if (!kind)
                {
                    SY_LOG_ERROR(K_RUNTIME_ROOT_LOG_CATEGORY,
                                 "{}:{} does not say what kind of device it is: {}; left out",
                                 backend.name(), number, status_name(kind.status()));
                    continue;
                }
                const Result<std::string> name = ask(*device, K_DEVICE_NAME);
                SY_LOG_INFO(K_RUNTIME_ROOT_LOG_CATEGORY, "device {} is {}:{}, {}", devices_.size(),
                            backend.name(), number, name ? name.value() : "without a name");
                devices_.push_back(std::make_unique<RuntimeDevice>(
                    backend, platform_position, devices_.size(), kind.value(), std::move(device)));
            }
            if (devices_.size() > devices_before)
            {
                platforms_.push_back({&backend, std::move(platform.name),
                                      std::move(platform.vendor), std::move(platform.version)});
            }
        }
    }
} // namespace SushiSYCL::Runtime
