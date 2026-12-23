/**************************************************************************/
/* host_kernel.hpp                                                        */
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
 * @file host_kernel.hpp
 * @brief Declares a kernel launch compiled through `sushisycl++` in two language modes.
 * @author Mustafa Garip
 * @see tests/compiler/host_target/README.md
 */

#pragma once

#include <string>

/// @brief Holds what a launch left behind.
struct HostKernelResult
{
        int value = 0;      /**< The kernel's result; 0 when it did not run. */
        std::string symbol; /**< The kernel name the front end handed to the launch. */
};

/// @brief Launches a kernel, compiled as C++17, that adds one to @p value.
HostKernelResult launch_host_kernel_cxx17(int value);

/// @brief Launches a kernel, compiled as C++26, that adds one to @p value.
HostKernelResult launch_host_kernel_cxx26(int value);
