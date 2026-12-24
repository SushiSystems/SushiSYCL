/**************************************************************************/
/* kernel_paths.hpp                                                       */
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
 * @file kernel_paths.hpp
 * @brief Declares the paths that launch a kernel compiled by `sushisycl++`.
 * @author Mustafa Garip
 * @see applications/benchmarks/launch/README.md
 */

#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "core_queue.hpp"
#include "launch_path.hpp"

namespace LaunchBenchmark
{
    /// @brief Returns the bytes of the one argument the empty kernel is launched with.
    [[nodiscard]] std::size_t kernel_argument_size() noexcept;

    /// @brief Returns the direct functions over @p queue, with a kernel that holds one pointer.
    /// @pre One of the paths of `open_sycl_paths` launches on the same device before it.
    [[nodiscard]] std::unique_ptr<LaunchPath> open_core_path(std::unique_ptr<CoreQueue> queue,
                                                             std::size_t group_size);

    /**
     * @brief Returns the ways of a SYCL program over @p queue.
     *
     * The first three launch the kernel of the core path, by a shortcut of the queue, by
     * `nd_launch` and in a command group. The last one holds an accessor in place of the pointer.
     */
    [[nodiscard]] std::vector<std::unique_ptr<LaunchPath>> open_sycl_paths(const sycl::queue& queue,
                                                                           std::size_t group_size);
} // namespace LaunchBenchmark
