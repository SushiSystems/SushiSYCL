/**************************************************************************/
/* cuda_modules.cpp                                                       */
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
 * @file cuda_modules.cpp
 * @brief Loads cubins and PTX on an NVIDIA GPU.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include "cuda_modules.hpp"

#include <array>
#include <utility>

#include <SushiSYCL/cuda/usable_cuda_code.hpp>
#include <SushiSYCL/cuda_interface/device_traits.hpp>
#include <SushiSYCL/cuda_interface/driver_address.hpp>
#include <SushiSYCL/logging/log.hpp>

#include "cuda_log_category.hpp"

namespace SushiSYCL::CudaBackend
{
    namespace
    {
        /// @brief Returns the compute capability of @p device, such as 86 for 8.6.
        int capability_of(const CudaDevice& device)
        {
            const auto ask = [&](CudaAttribute attribute)
            {
                return CudaInterface::read_attribute<CudaVendor>(device.api(), attribute,
                                                                 device.number());
            };
            return static_cast<int>(ask(CudaAttribute::ArchitectureMajor) * 10 +
                                    ask(CudaAttribute::ArchitectureMinor));
        }
    } // namespace

    CudaModules::CudaModules(std::shared_ptr<const CudaDevice> device)
        : DriverModules(device), capability_(capability_of(*device))
    {
    }

    std::vector<GpuBackend::CodeBytes>
    CudaModules::usable_code(const DeviceImage::Image& image) const
    {
        return usable_cuda_code(image, capability_);
    }

    Result<GpuBackend::ModuleHandle> CudaModules::load_module(GpuBackend::CodeBytes code)
    {
        const Status entered = device().enter();
        if (entered != Status::Ok)
        {
            return entered;
        }
        std::array<char, 1024> log{};
        std::array<int, 2> options{K_JIT_ERROR_LOG, K_JIT_ERROR_LOG_SIZE};
        std::array<void*, 2> values{log.data(), CudaInterface::pointer_of(log.size())};
        void* module = nullptr;
        const CudaApi& api = device().api();
        const int error =
            api.module_load_data_ex(&module, code.data(), static_cast<unsigned>(options.size()),
                                    options.data(), values.data());
        if (error != 0)
        {
            SY_LOG_WARN(K_CUDA_LOG_CATEGORY,
                        "the driver refuses {} bytes of device code: {}{}{}; the next code of the "
                        "image is tried, if it has one",
                        code.size(), CudaInterface::error_name(api.get_error_name, error),
                        log[0] == '\0' ? "" : ", ", log.data());
            return CudaInterface::driver_status(error);
        }
        return GpuBackend::handle_of<GpuBackend::ModuleHandle>(module);
    }

    std::optional<std::size_t> CudaModules::argument_size(GpuBackend::FunctionHandle function)
    {
        std::size_t offset = 0;
        std::size_t size = 0;
        const auto& ask = device().api().func_get_param_info;
        if (!ask || device().call(ask, GpuBackend::object_of<void*>(function), std::size_t{0},
                                  &offset, &size) != Status::Ok)
        {
            return std::nullopt;
        }
        return size;
    }
} // namespace SushiSYCL::CudaBackend
