/**************************************************************************/
/* kernel_loader.hpp                                                      */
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
 * @file kernel_loader.hpp
 * @brief Declares how a backend is given the code of a kernel.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

#include <span>
#include <string_view>

#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/device_image/image.hpp>
#include <SushiSYCL/kernel_slots/kernel_facts.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::TargetHost
{
    struct HostKernel;
} // namespace SushiSYCL::TargetHost

namespace SushiSYCL::Runtime
{
    /// @brief Holds every form in which a program carries one kernel; a backend takes the one it
    /// can run.
    struct KernelCode
    {
            std::string_view name; /**< Holds the symbol of the kernel's entry point. */
            const TargetHost::HostKernel* host_kernel =
                nullptr; /**< Runs the kernel on the CPU; null when it was not compiled for it. */
            std::span<const DeviceImage::Image* const>
                images; /**< Lists the images that hold the kernel for a device. */
    };

    /// @brief Makes the kernels of programs ready to launch on one device; any thread may call it.
    class KernelLoader
    {
        public:
            virtual ~KernelLoader() = default;

            /**
             * @brief Returns the handle that launches the kernel of @p code.
             *
             * An image is known by its address, so it stays where it is until it is released.
             *
             * @return `Status::Unsupported` when the device runs none of the forms.
             */
            [[nodiscard]] virtual Result<KernelHandle> load(const KernelCode& code) = 0;

            /// @brief Returns how the kernel behind @p kernel, a handle of `load`, runs on the
            /// device.
            [[nodiscard]] virtual Result<KernelFacts> describe(KernelHandle kernel) = 0;

            /// @brief Forgets what came from @p image, if anything; its handles are no longer valid.
            virtual void release(const DeviceImage::Image& image) noexcept = 0;
    };
} // namespace SushiSYCL::Runtime
