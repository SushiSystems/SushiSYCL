/**************************************************************************/
/* host_kernel.cpp                                                        */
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
 * @file host_kernel.cpp
 * @brief Defines the kernel launch of one language mode, which SY_LANGUAGE_MODE names.
 * @author Mustafa Garip
 * @see tests/compiler/host_target/README.md
 */

#include "host_kernel.hpp"

#include <utility>

#if !defined(__SUSHISYCL_HOST_TARGET__)
#error "The host target defines __SUSHISYCL_HOST_TARGET__ in the host pass."
#endif

/// @brief Names the kernel.
class HostKernel;

namespace
{
    /// @brief The symbol of the last launch of this source.
    std::string last_symbol;

    /// @brief Takes a launch from the front end and runs the kernel at once.
    template <typename Name, typename Kernel>
    void sycl_kernel_launch(const char* symbol, Kernel kernel)
    {
        last_symbol = symbol;
        kernel();
    }

    /// @brief The entry point the front end replaces with a launch.
    template <typename Name, typename Kernel>
    [[clang::sycl_kernel_entry_point(Name)]] void enter_kernel(Kernel kernel)
    {
        kernel();
    }

    /// @brief Launches the kernel that writes @p value plus one.
    HostKernelResult launch(int value)
    {
        int result = 0;
        enter_kernel<HostKernel>(
            [value, output = &result]
            {
                *output = value + 1;
            });
        return {result, std::exchange(last_symbol, {})};
    }
} // namespace

#if SY_LANGUAGE_MODE == 17
static_assert(__cplusplus == 201703L);

HostKernelResult launch_host_kernel_cxx17(int value)
{
    return launch(value);
}
#else
static_assert(__cplusplus > 202302L);

HostKernelResult launch_host_kernel_cxx26(int value)
{
    return launch(value);
}
#endif
