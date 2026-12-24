/**************************************************************************/
/* main.cpp                                                               */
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
 * @file main.cpp
 * @brief Measures what the direct functions and a SYCL program add to a loop over `cuLaunchKernel`.
 * @author Mustafa Garip
 * @see applications/benchmarks/launch/README.md
 */

#include <iostream>
#include <memory>
#include <utility>
#include <vector>

#include <SushiSYCL/cuda/cuda_library.hpp>
#include <SushiSYCL/devices/backend.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/intel_descriptors/identity_descriptors.hpp>
#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/queues/queue_properties.hpp>

#include "bare_cuda_path.hpp"
#include "core_queue.hpp"
#include "kernel_paths.hpp"
#include "launch_path.hpp"
#include "launch_timing.hpp"
#include "run_options.hpp"

namespace
{
    using LaunchBenchmark::LaunchPath;
    using LaunchBenchmark::RunOptions;

    /// @brief Adds the bare loop to @p paths, or prints that the device of @p queue has none.
    /// @return False when an NVIDIA device refuses the loop.
    bool add_bare_path(const sycl::queue& queue, const RunOptions& options,
                       std::vector<std::unique_ptr<LaunchPath>>& paths)
    {
        if (queue.get_backend() != sycl::backend::ext_oneapi_cuda)
        {
            std::cout << "bare_cuLaunchKernel skipped: the device is not one of CUDA\n";
            return true;
        }
        std::unique_ptr<LaunchPath> path = LaunchBenchmark::open_bare_cuda_path(
            SushiSYCL::CudaBackend::load_cuda_api(),
            {queue.get_device().get_info<sycl::ext::intel::info::device::uuid>(),
             LaunchBenchmark::kernel_argument_size(), options.group_size});
        if (path == nullptr)
        {
            return false;
        }
        paths.push_back(std::move(path));
        return true;
    }

    /// @brief Measures every path on the default device.
    /// @return Whether every launch ran.
    bool measure(const RunOptions& options)
    {
        const sycl::queue queue{sycl::property::queue::in_order{}};
        std::cout << "device: " << queue.get_device().get_info<sycl::info::device::name>()
                  << "\nbuild: " << SY_BENCHMARK_BUILD << '\n';
        std::unique_ptr<LaunchBenchmark::CoreQueue> core = LaunchBenchmark::CoreQueue::open(queue);
        if (core == nullptr)
        {
            std::cerr << "launch: the device gives no stream\n";
            return false;
        }
        std::vector<std::unique_ptr<LaunchPath>> paths;
        if (!add_bare_path(queue, options, paths))
        {
            return false;
        }
        std::vector<std::unique_ptr<LaunchPath>> sycl_paths =
            LaunchBenchmark::open_sycl_paths(queue, options.group_size);
        // The first launch of the kernel finds its code, which the core path does not look for.
        if (!sycl_paths.front()->launch() || !sycl_paths.front()->wait())
        {
            return false;
        }
        paths.push_back(LaunchBenchmark::open_core_path(std::move(core), options.group_size));
        for (std::unique_ptr<LaunchPath>& path : sycl_paths)
        {
            paths.push_back(std::move(path));
        }
        return LaunchBenchmark::time_paths(paths, options, std::cout);
    }
} // namespace

int main(int count, char** arguments)
{
    const LaunchBenchmark::ParsedOptions parsed =
        LaunchBenchmark::parse_options({arguments + (count > 0 ? 1 : 0), arguments + count});
    if (!parsed.error.empty())
    {
        std::cerr << "launch: " << parsed.error << '\n';
        return 2;
    }
    try
    {
        return measure(parsed.options) ? 0 : 1;
    }
    catch (const sycl::exception& failure)
    {
        std::cerr << "launch: " << failure.what() << '\n';
        return 1;
    }
}
