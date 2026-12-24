/**************************************************************************/
/* compile_user_kernel.cpp                                                */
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
 * @file compile_user_kernel.cpp
 * @brief Checks that a kernel is the one the program gave, unless a specialisation says otherwise.
 * @author Mustafa Garip
 * @see tests/direct/commands/README.md
 */

#include <SushiSYCL/commands/user_kernel.hpp>

#include <type_traits>

namespace UserKernelChecks
{
    /// @brief Is a kernel of a program.
    struct Kernel
    {
    };

    /// @brief Wraps a kernel.
    template <typename Inner>
    struct Wrapper
    {
            Inner inner; /**< Is the wrapped kernel. */
    };
} // namespace UserKernelChecks

/// @brief Names the kernel inside the wrapper.
template <typename Inner>
struct SushiSYCL::UserKernel<UserKernelChecks::Wrapper<Inner>> : SushiSYCL::UserKernel<Inner>
{
};

using namespace UserKernelChecks;

static_assert(std::is_same_v<SushiSYCL::UserKernel<Kernel>::Type, Kernel>);
static_assert(std::is_same_v<SushiSYCL::UserKernel<Wrapper<Wrapper<Kernel>>>::Type, Kernel>);
