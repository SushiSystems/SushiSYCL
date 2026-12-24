/**************************************************************************/
/* cuda_open_device.hpp                                                   */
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
 * @file cuda_open_device.hpp
 * @brief Declares a device of CUDA that is open, through which every call goes.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <memory>

#include <SushiSYCL/cuda/driver_api.hpp>
#include <SushiSYCL/gpu_driver/driver_status.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

#include "cuda_errors.hpp"

namespace SushiSYCL::CudaBackend
{
    /// @brief Holds a reference on the primary context of a device and calls the driver in it; any
    /// thread may use it.
    class CudaOpenDevice final
    {
        public:
            /// @brief Opens the device @p device of @p api.
            [[nodiscard]] static Result<std::shared_ptr<const CudaOpenDevice>>
            open(std::shared_ptr<const CudaApi> api, int device);

            CudaOpenDevice(const CudaOpenDevice&) = delete;
            CudaOpenDevice& operator=(const CudaOpenDevice&) = delete;
            CudaOpenDevice(CudaOpenDevice&&) = delete;
            CudaOpenDevice& operator=(CudaOpenDevice&&) = delete;
            ~CudaOpenDevice();

            /// @brief Returns the functions of the driver.
            [[nodiscard]] const CudaApi& api() const noexcept
            {
                return *api_;
            }

            /// @brief Returns the driver's number of the device.
            [[nodiscard]] int number() const noexcept
            {
                return number_;
            }

            /// @brief Returns the primary context of the device.
            [[nodiscard]] void* context() const noexcept
            {
                return context_;
            }

            /// @brief Makes the context current on this thread.
            Status enter() const;

            /// @brief Enters the context, calls @p function and logs a failure under @p name.
            template <typename Function, typename... Arguments>
            Status call(const char* name, Function function, Arguments... arguments) const
            {
                const Status entered = enter();
                if (entered != Status::Ok)
                {
                    return entered;
                }
                const int error = function(arguments...);
                if (error != 0)
                {
                    log_cuda_error(*api_, name, error);
                }
                return GpuBackend::driver_status(error);
            }

        private:
            /// @brief Names the device @p number of @p api.
            CudaOpenDevice(std::shared_ptr<const CudaApi> api, int number) noexcept;

            std::shared_ptr<const CudaApi> api_;
            int number_;
            void* context_ = nullptr;
    };
} // namespace SushiSYCL::CudaBackend
