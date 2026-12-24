/**************************************************************************/
/* level_zero_backend.cpp                                                 */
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
 * @file level_zero_backend.cpp
 * @brief Lists the Intel GPUs of the machine.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include <SushiSYCL/level_zero/level_zero_backend.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <utility>

#include <SushiSYCL/gpu_driver/gpu_device.hpp>
#include <SushiSYCL/logging/log.hpp>

#include "importable_kinds.hpp"
#include "level_zero_context.hpp"
#include "level_zero_driver.hpp"
#include "level_zero_errors.hpp"
#include "level_zero_log_category.hpp"
#include "level_zero_traits.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    namespace
    {
        /// @brief Returns the drivers of the machine, or none when Level Zero refuses.
        std::vector<void*> drivers_of(const LevelZeroApi& api)
        {
            std::uint32_t count = 0;
            if (api.init(K_INIT_GPU_ONLY) != 0 || api.driver_get(&count, nullptr) != 0)
            {
                return {};
            }
            std::vector<void*> drivers(count);
            return api.driver_get(&count, drivers.data()) == 0 ? drivers : std::vector<void*>{};
        }

        /// @brief Returns the devices of @p driver.
        std::vector<void*> devices_of(const LevelZeroApi& api, void* driver)
        {
            std::uint32_t count = 0;
            if (checked("zeDeviceGet", api.device_get(driver, &count, nullptr)) != Status::Ok)
            {
                return {};
            }
            std::vector<void*> devices(count);
            const Status status =
                checked("zeDeviceGet", api.device_get(driver, &count, devices.data()));
            return status == Status::Ok ? devices : std::vector<void*>{};
        }

        /// @brief Returns the version of @p driver as Intel writes it, such as `1.6.33578`.
        std::string driver_version_of(const LevelZeroApi& api, void* driver)
        {
            DriverProperties properties;
            static_cast<void>(api.driver_get_properties(driver, &properties));
            const std::uint32_t version = properties.version;
            return std::to_string(version >> 24) + "." + std::to_string(version >> 16 & 0xff) +
                   "." + std::to_string(version & 0xffff);
        }

        /// @brief Returns whether @p driver has in-order command lists, and logs one that is too old.
        bool is_new_enough(const LevelZeroApi& api, void* driver)
        {
            std::uint32_t version = 0;
            static_cast<void>(api.driver_get_api_version(driver, &version));
            if (version >= K_API_VERSION)
            {
                return true;
            }
            SY_LOG_WARN(K_LEVEL_ZERO_LOG_CATEGORY,
                        "a driver offers Level Zero {}.{} and 1.7 is needed; its GPUs are not "
                        "listed, and a newer driver from the GPU's maker adds them",
                        version >> 16, version & 0xffff);
            return false;
        }

        /// @brief Adds the GPUs of @p driver to @p platform.
        void add_gpus(Runtime::Platform& platform, std::shared_ptr<const LevelZeroApi> functions,
                      void* driver)
        {
            const LevelZeroApi& api = *functions;
            const Result<std::shared_ptr<LevelZeroContext>> context =
                LevelZeroContext::open(std::move(functions), driver);
            if (!context)
            {
                return;
            }
            const std::vector<Runtime::ExternalSemaphoreKind> semaphore_kinds =
                importable_semaphores(api, driver);
            for (void* const device : devices_of(api, driver))
            {
                DeviceProperties properties;
                const Status status = checked("zeDeviceGetProperties",
                                              api.device_get_properties(device, &properties));
                if (status != Status::Ok || properties.kind != K_DEVICE_GPU)
                {
                    continue;
                }
                GpuBackend::GpuTraits traits =
                    read_level_zero_traits(api, device, properties, platform.version);
                traits.semaphore_kinds = semaphore_kinds;
                platform.devices.push_back(std::make_unique<GpuBackend::GpuDevice>(
                    GpuBackend::gpu_facts(traits),
                    [context = context.value(), device]
                    {
                        return LevelZeroDriver::open(context, device);
                    }));
            }
        }
    } // namespace

    LevelZeroBackend::LevelZeroBackend(LevelZeroApiLoader load) : load_(std::move(load))
    {
    }

    std::string_view LevelZeroBackend::name() const noexcept
    {
        return "level_zero";
    }

    std::uint32_t LevelZeroBackend::number() const noexcept
    {
        return K_NUMBER;
    }

    std::vector<Runtime::Platform> LevelZeroBackend::find_platforms()
    {
        const LoadedLevelZeroApi loaded = load_();
        std::vector<Runtime::Platform> platforms;
        if (loaded.api == nullptr)
        {
            SY_LOG_INFO(K_LEVEL_ZERO_LOG_CATEGORY, "no Intel GPU is listed: {}", loaded.problem);
            return platforms;
        }
        for (void* const driver : drivers_of(*loaded.api))
        {
            if (!is_new_enough(*loaded.api, driver))
            {
                continue;
            }
            Runtime::Platform platform;
            platform.name = "Intel Level Zero";
            platform.vendor = "Intel Corporation";
            platform.version = driver_version_of(*loaded.api, driver);
            add_gpus(platform, loaded.api, driver);
            if (!platform.devices.empty())
            {
                platforms.push_back(std::move(platform));
            }
        }
        if (platforms.empty())
        {
            SY_LOG_INFO(K_LEVEL_ZERO_LOG_CATEGORY, "no Intel GPU is listed: Level Zero finds none");
        }
        return platforms;
    }
} // namespace SushiSYCL::LevelZeroBackend
