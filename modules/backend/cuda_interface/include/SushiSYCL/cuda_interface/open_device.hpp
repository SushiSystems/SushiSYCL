/**************************************************************************/
/* open_device.hpp                                                        */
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
 * @file open_device.hpp
 * @brief Declares OpenDevice, through which every call to an open device goes.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <memory>
#include <utility>

#include <SushiSYCL/cuda_interface/driver_errors.hpp>
#include <SushiSYCL/cuda_interface/vendor.hpp>
#include <SushiSYCL/dynamic_library/named_function.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Holds the context of a device and calls the driver in it; any thread may use it.
    template <Vendor Type>
    class OpenDevice final
    {
        public:
            using Api = typename Type::Api;         /**< Holds the functions of the driver. */
            using Context = typename Type::Context; /**< Is what a call has to be made in. */

            /// @brief Opens the device @p number of @p api.
            [[nodiscard]] static Result<std::shared_ptr<const OpenDevice>>
            open(std::shared_ptr<const Api> api, int number)
            {
                const std::shared_ptr<OpenDevice> opened(new OpenDevice(std::move(api), number));
                if (const Status status = opened->context_.open(); status != Status::Ok)
                {
                    return status;
                }
                return std::shared_ptr<const OpenDevice>(opened);
            }

            OpenDevice(const OpenDevice&) = delete;
            OpenDevice& operator=(const OpenDevice&) = delete;
            OpenDevice(OpenDevice&&) = delete;
            OpenDevice& operator=(OpenDevice&&) = delete;
            ~OpenDevice() = default;

            /// @brief Returns the functions of the driver.
            [[nodiscard]] const Api& api() const noexcept
            {
                return *api_;
            }

            /// @brief Returns the driver's number of the device.
            [[nodiscard]] int number() const noexcept
            {
                return number_;
            }

            /// @brief Returns the context of the device.
            [[nodiscard]] const Context& context() const noexcept
            {
                return context_;
            }

            /// @brief Makes the context current on this thread.
            Status enter() const
            {
                return context_.enter();
            }

            /// @brief Enters the context, calls @p function and logs a failure under its name.
            template <typename Signature, typename... Arguments>
            Status call(const NamedFunction<Signature>& function, Arguments... arguments) const
            {
                const Status entered = enter();
                return entered == Status::Ok
                           ? checked<Type>(*api_, function.name(), function(arguments...))
                           : entered;
            }

        private:
            /// @brief Names the device @p number of @p api.
            OpenDevice(std::shared_ptr<const Api> api, int number)
                : api_(std::move(api)), number_(number), context_(*api_, number)
            {
            }

            std::shared_ptr<const Api> api_;
            int number_;
            Context context_;
    };
} // namespace SushiSYCL::CudaInterface
