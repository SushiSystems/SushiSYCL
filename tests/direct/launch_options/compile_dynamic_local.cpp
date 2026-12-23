/**************************************************************************/
/* compile_dynamic_local.cpp                                              */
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
 * @file compile_dynamic_local.cpp
 * @brief Checks how much local memory the option asks for.
 * @author Mustafa Garip
 * @see tests/direct/launch_options/README.md
 */

#include <SushiSYCL/launch_options/dynamic_local.hpp>

#include <cstddef>

#include <SushiSYCL/commands/is_launch_option.hpp>
#include <SushiSYCL/commands/launch_request.hpp>

namespace DynamicLocalChecks
{
    /// @brief Returns the bytes a launch asks for with @p count elements.
    template <typename Element>
    constexpr std::size_t bytes_of(std::size_t count)
    {
        SushiSYCL::LaunchRequest request;
        SushiSYCL::DynamicLocal<Element>{count}.apply_to(request);
        return request.dynamic_local_size;
    }
} // namespace DynamicLocalChecks

static_assert(SushiSYCL::is_launch_option_v<SushiSYCL::DynamicLocal<float>>);
static_assert(DynamicLocalChecks::bytes_of<double>(10) == 80);
static_assert(DynamicLocalChecks::bytes_of<char>(0) == 0);
