/**************************************************************************/
/* launch.hpp                                                             */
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
 * @file launch.hpp
 * @brief Declares the function every kernel launch goes through.
 * @author Mustafa Garip
 * @see modules/direct/launch/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/commands/is_commands.hpp>
#include <SushiSYCL/commands/is_launch_option.hpp>
#include <SushiSYCL/commands/is_launch_shape.hpp>
#include <SushiSYCL/commands/kernel_needs.hpp>
#include <SushiSYCL/commands/launch_request.hpp>
#include <SushiSYCL/commands/may_copy_bytes.hpp>
#include <SushiSYCL/kernel_entry/front_end.hpp>
#include <SushiSYCL/kernel_entry/kernel_entry.hpp>
#include <SushiSYCL/kernel_entry/kernel_name.hpp>
#include <SushiSYCL/kernel_entry/launch_argument.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/target_contract/gpu_range_group.hpp>

namespace SushiSYCL
{
    /**
     * @brief Runs @p kernel once for each work-item of @p shape, as a command of @p commands.
     *
     * A shape without one gives no command. A work-group size of 0, or one the kernel does not take,
     * returns `Status::InvalidGroupSize`. The kernel object is copied before the call returns.
     * @tparam Name The kernel's name, or `void` to name it by its type.
     * @tparam Options Types that model `is_launch_option_v`, applied from left to right.
     */
    template <typename Name = void, typename Commands, typename Shape, typename Kernel,
              typename... Options>
    Status launch(Commands& commands, const Shape& shape, const Kernel& kernel,
                  const Options&... options)
    {
        static_assert(is_commands_v<Commands>, "The first argument of a launch takes commands.");
        static_assert(is_launch_shape_v<Shape, Kernel>,
                      "A kernel is a const callable that takes the index of its launch.");
        static_assert(may_copy_bytes_v<Kernel>,
                      "A kernel captures values whose bytes can be copied to the device.");
        static_assert((is_launch_option_v<Options> && ...),
                      "What follows the kernel of a launch is an option, such as DynamicLocal.");
        LaunchRequest request;
        request.global_size = shape.global_size();
        request.local_size = shape.local_size();
        (options.apply_to(request), ...);
        if (runs_group_items_v<Shape, Kernel> &&
            (request.local_size.is_empty() ||
             !KernelNeeds<Kernel>::K_GROUPS.takes(request.local_size)))
        {
            return Status::InvalidGroupSize;
        }
        if (request.global_size.is_empty())
        {
            return Status::Ok;
        }
        request.runs_together =
            request.runs_together || KernelNeeds<Kernel>::K_GROUPS.runs_together;
        if constexpr (!KernelNeeds<Kernel>::K_DEVICE.is_empty())
        {
            request.device_needs = &KernelNeeds<Kernel>::K_DEVICE;
        }
#if SUSHISYCL_COMPILES_KERNELS
        using Argument = LaunchArgument<Shape, Kernel>;
        KernelEntry entry(
            &commands,
            [](void* receiver, const LaunchRequest& filled)
            {
                return static_cast<Commands*>(receiver)->launch(filled);
            },
            request);
        using Named = KernelName<Name, Argument>;
        if constexpr (!Argument::K_HAS_WORK_GROUPS && !Argument::K_ALWAYS_FILLS_GROUPS)
        {
            if (fills_range_groups(request.global_size.item_count()))
            {
                entry.template enter_full_range<Named>(Argument{shape, kernel});
                return entry.status();
            }
        }
        entry.template enter<Named>(Argument{shape, kernel});
        return entry.status();
#else
        static_assert(!std::is_same_v<Shape, Shape>,
                      "A source that launches kernels is compiled by sushisycl++ with -fsycl.");
        static_cast<void>(commands);
        static_cast<void>(kernel);
        return Status::Unsupported;
#endif
    }
} // namespace SushiSYCL
