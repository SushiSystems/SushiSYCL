/**************************************************************************/
/* listed_kernels.hpp                                                     */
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
 * @file listed_kernels.hpp
 * @brief Declares kernels a test registers as a queue does.
 * @author Mustafa Garip
 * @see tests/api/kernel_bundles/README.md
 */

#pragma once

#pragma once

#include <cstdint>

#include <SushiSYCL/kernel_bundles/register_kernel.hpp>
#include <SushiSYCL/launch_shapes/index64.hpp>
#include <SushiSYCL/launch_shapes/range64.hpp>

namespace SushiSYCL::KernelBundlesTests
{
    /// @brief Is launched under its own type.
    struct TypedKernel
    {
            void operator()(Index64<1>) const
            {
            }
    };

    /// @brief Is launched under the name `GivenName`.
    struct RenamedKernel
    {
            void operator()(Index64<1>) const
            {
            }
    };

    /// @brief Names `RenamedKernel`.
    class GivenName;

    /// @brief Is a type no queue launches.
    struct UnlaunchedKernel
    {
    };

    /// @brief Registers the first two kernels, whether or not anybody calls it.
    inline void list_kernels_of_the_tests()
    {
        Api::register_kernel<void, Range64<1>, TypedKernel>();
        Api::register_kernel<GivenName, Range64<1>, RenamedKernel>();
    }
} // namespace SushiSYCL::KernelBundlesTests
