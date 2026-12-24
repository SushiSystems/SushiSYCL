/**************************************************************************/
/* device_listing.hpp                                                     */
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
 * @file device_listing.hpp
 * @brief Lists the devices a driver finds.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <memory>
#include <string_view>

#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/cuda_interface/device_traits.hpp>
#include <SushiSYCL/cuda_interface/driver_errors.hpp>
#include <SushiSYCL/cuda_interface/vendor.hpp>
#include <SushiSYCL/dynamic_library/loaded_functions.hpp>
#include <SushiSYCL/gpu_driver/gpu_device.hpp>
#include <SushiSYCL/intel_device_info/intel_device_queries.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Logs why no GPU of @p vendor is listed.
    void log_no_device(std::string_view vendor, std::string_view reason);

    /// @brief Returns how many devices the driver @p loaded finds; without one it logs why.
    template <Vendor Type>
    [[nodiscard]] int count_devices(const LoadedFunctions<typename Type::Api>& loaded)
    {
        if (loaded.table == nullptr)
        {
            log_no_device(Type::K_NAME, loaded.problem);
            return 0;
        }
        const typename Type::Api& api = *loaded.table;
        int count = 0;
        int error = api.init(0);
        if (error == 0)
        {
            error = api.device_get_count(&count);
        }
        if (error != 0 || count == 0)
        {
            log_no_device(Type::K_NAME, error == 0 ? "the driver finds none"
                                                   : error_name(api.get_error_name, error));
            return 0;
        }
        return count;
    }

    /// @brief Opens the device @p device of @p api.
    template <Vendor Type>
    using DeviceOpener =
        Result<GpuBackend::GpuDriver> (*)(std::shared_ptr<const typename Type::Api> api, int device);

    /// @brief Returns the device @p device of @p api, which has @p traits and is opened by @p open.
    template <Vendor Type>
    [[nodiscard]] std::unique_ptr<Runtime::Device>
    list_device(const std::shared_ptr<const typename Type::Api>& api, int device,
                const GpuBackend::GpuTraits& traits, DeviceOpener<Type> open)
    {
        return std::make_unique<GpuBackend::GpuDevice>(
            GpuBackend::gpu_facts(traits),
            [api, device, open]
            {
                return open(api, device);
            },
            GpuBackend::LiveAnswers{{Runtime::K_FREE_MEMORY.name(), [api, device]
                                     {
                                         return read_free_memory<Type>(*api, device);
                                     }}});
    }
} // namespace SushiSYCL::CudaInterface
