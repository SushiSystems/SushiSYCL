/**************************************************************************/
/* requested_launch.cpp                                                   */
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
 * @file requested_launch.cpp
 * @brief Turns a program's launch into one a backend takes.
 * @author Mustafa Garip
 * @see modules/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/requested_launch.hpp>

namespace SushiSYCL::Api
{
    Runtime::KernelLaunch kernel_launch_of(const LaunchRequest& request,
                                           Runtime::KernelHandle kernel) noexcept
    {
        const auto& global = request.global_size.counts;
        const auto& local = request.local_size.counts;
        Runtime::KernelLaunch launch;
        launch.kernel = kernel;
        launch.argument = request.argument;
        launch.argument_size = request.argument_size;
        launch.argument_alignment = request.argument_alignment;
        launch.global_range = {global[0], global[1], global[2]};
        launch.local_range = {local[0], local[1], local[2]};
        launch.dynamic_local_size = request.dynamic_local_size;
        return launch;
    }
} // namespace SushiSYCL::Api
