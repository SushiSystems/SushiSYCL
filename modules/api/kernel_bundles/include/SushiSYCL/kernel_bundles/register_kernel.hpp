/**************************************************************************/
/* register_kernel.hpp                                                    */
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
 * @file register_kernel.hpp
 * @brief Declares how the launch of a kernel makes the kernel known by its name.
 * @author Mustafa Garip
 * @see modules/api/kernel_bundles/README.md
 */

#pragma once

#include <SushiSYCL/kernel_entry/front_end.hpp>

#if SUSHISYCL_COMPILES_KERNELS && !defined(__SYCL_DEVICE_ONLY__)
#include <SushiSYCL/commands/user_kernel.hpp>
#include <SushiSYCL/kernel_bundles/kernel_registration.hpp>
#include <SushiSYCL/kernel_entry/kernel_name.hpp>
#include <SushiSYCL/kernel_entry/kernel_slot_of.hpp>
#include <SushiSYCL/kernel_entry/launch_argument.hpp>
#endif

namespace SushiSYCL::Api
{
#if SUSHISYCL_COMPILES_KERNELS && !defined(__SYCL_DEVICE_ONLY__)
    /// @brief Registers the launch of a @p Kernel over a @p Shape when the binary loads.
    template <typename Name, typename Shape, typename Kernel>
    [[gnu::visibility("hidden")]] inline const KernelRegistration kernel_registration_of{
        Runtime::NamedKernel{
            __builtin_sycl_unique_stable_name(KernelName<Name, typename UserKernel<Kernel>::Type>),
            &kernel_slot_of<KernelName<Name, LaunchArgument<Shape, Kernel>>,
                            LaunchArgument<Shape, Kernel>>}};
#endif

    /**
     * @brief Makes a kernel known from the start of the program, wherever the call is.
     *
     * A device pass knows no list, and neither does another compiler.
     *
     * @tparam Name The kernel's name, or `void` to name it by the type the program gave.
     */
    template <typename Name, typename Shape, typename Kernel>
    void register_kernel() noexcept
    {
#if SUSHISYCL_COMPILES_KERNELS && !defined(__SYCL_DEVICE_ONLY__)
        // The compiler makes the object, and its constructor's call, for a use of its address.
        static_cast<void>(&kernel_registration_of<Name, Shape, Kernel>);
#endif
    }
} // namespace SushiSYCL::Api
