/**************************************************************************/
/* kernel_scratch.hpp                                                     */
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
 * @file kernel_scratch.hpp
 * @brief Declares the option that lends a kernel memory of its queue.
 * @author Mustafa Garip
 * @see modules/direct/launch_options/README.md
 */

#pragma once

#include <SushiSYCL/commands/launch_request.hpp>
#include <SushiSYCL/commands/scratch_request.hpp>
#include <SushiSYCL/kernel_entry/launch_argument.hpp>

namespace SushiSYCL
{
    /**
     * @brief Lends the kernel memory of the queue until it has ended.
     *
     * @tparam Shape The shape of the launch the option belongs to.
     * @tparam Kernel The kernel of that launch, which takes the memory with
     *         `take_scratch(const ScratchMemory&)`.
     */
    template <typename Shape, typename Kernel>
    struct KernelScratch
    {
            ScratchSize size; /**< Counts the memory. */

            /// @brief Asks @p request for the memory.
            constexpr void apply_to(LaunchRequest& request) const noexcept
            {
                request.scratch = {size, &KernelScratch::place};
            }

        private:
            /// @brief Hands @p memory to the kernel of the launch argument @p argument.
            static void place(void* argument, const ScratchMemory& memory)
            {
                static_cast<LaunchArgument<Shape, Kernel>*>(argument)->kernel.take_scratch(memory);
            }
    };
} // namespace SushiSYCL
