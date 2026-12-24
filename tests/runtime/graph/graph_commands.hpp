/**************************************************************************/
/* graph_commands.hpp                                                     */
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
 * @file graph_commands.hpp
 * @brief Holds commands the tests of graphs put into nodes.
 * @author Mustafa Garip
 * @see tests/runtime/graph/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/graph/graph_node.hpp>
#include <SushiSYCL/submission/held_launch.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>
#include <SushiSYCL/usm/scratch_block.hpp>

/// @brief Is a kernel object that knows the memory it borrows.
struct BorrowingKernel
{
        SushiSYCL::Runtime::ScratchBlock block; /**< Is empty until somebody lends memory. */
};

/// @brief Returns the launch of @p kernel over @p items work-items; it points to @p kernel.
inline SushiSYCL::Runtime::KernelLaunch launch_of(const BorrowingKernel& kernel,
                                                  std::uint64_t items)
{
    SushiSYCL::Runtime::KernelLaunch launch;
    launch.kernel = &kernel;
    launch.argument = &kernel;
    launch.argument_size = sizeof(BorrowingKernel);
    launch.argument_alignment = alignof(BorrowingKernel);
    launch.global_range = {1, 1, items};
    return launch;
}

/// @brief Returns a loan of @p counters and @p bytes that a `BorrowingKernel` learns of.
inline SushiSYCL::Runtime::ScratchLoan loan_of(std::uint64_t counters, std::uint64_t bytes)
{
    return {counters, bytes, [](void* argument, const SushiSYCL::Runtime::ScratchBlock& block)
            {
                static_cast<BorrowingKernel*>(argument)->block = block;
            }};
}

/// @brief Returns the node of a kernel over @p items work-items that borrows @p scratch.
inline SushiSYCL::Runtime::KernelNode kernel_node(std::uint64_t items,
                                                  SushiSYCL::Runtime::ScratchLoan scratch = {})
{
    const BorrowingKernel kernel;
    return {std::make_shared<const SushiSYCL::Runtime::HeldLaunch>(launch_of(kernel, items)),
            static_cast<SushiSYCL::Runtime::ScratchLoan&&>(scratch)};
}

/// @brief Returns a copy of @p size bytes, which no test lets a device do.
inline SushiSYCL::Runtime::CopyCommand copy_node(std::size_t size)
{
    return {nullptr, nullptr, size};
}
