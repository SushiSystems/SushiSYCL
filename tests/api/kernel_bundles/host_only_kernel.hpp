/**************************************************************************/
/* host_only_kernel.hpp                                                   */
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
 * @file host_only_kernel.hpp
 * @brief Declares a kernel the host has code for and one no device has.
 * @author Mustafa Garip
 * @see tests/api/kernel_bundles/README.md
 */

#pragma once

#pragma once

#include <cstdint>

#include <SushiSYCL/kernel_bundles/kernel_registration.hpp>
#include <SushiSYCL/kernel_slots/kernel_slot.hpp>
#include <SushiSYCL/kernel_slots/named_kernel.hpp>
#include <SushiSYCL/target_host/host_kernel.hpp>

namespace SushiSYCL::KernelBundlesTests
{
    /// @brief Does nothing.
    struct EmptyKernel
    {
            void operator()(std::uint64_t, std::uint64_t, std::uint64_t) const
            {
            }
    };

    /// @brief Keeps two kernels in the list of the program for the length of a test.
    struct ListedKernels
    {
            Runtime::KernelSlot host_slot{
                "host only", this, &TargetHost::K_RANGE_KERNEL<EmptyKernel>, {}};
            Runtime::KernelSlot bare_slot{"no code", this, nullptr, {}};
            Runtime::NamedKernel host{"HostOnly", &host_slot}; /**< Runs on the host. */
            Runtime::NamedKernel bare{"NoCode", &bare_slot};   /**< Runs on no device. */
            Api::KernelRegistration host_registration{host};
            Api::KernelRegistration bare_registration{bare};
    };
} // namespace SushiSYCL::KernelBundlesTests
