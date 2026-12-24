/**************************************************************************/
/* kernel_functions.hpp                                                   */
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
 * @file kernel_functions.hpp
 * @brief Declares the functions that launch a kernel or a host task and return no event.
 * @author Mustafa Garip
 * @see modules/extension/enqueue_functions/README.md
 */

#pragma once

#include <SushiSYCL/enqueue_functions/launch_config.hpp>
#include <SushiSYCL/index_space/nd_range.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/queues/handler.hpp>
#include <SushiSYCL/queues/queue.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Runs @p kernel once in @p target.
            template <typename KernelName = void, typename Kernel>
            void single_task(queue target, const Kernel& kernel)
            {
                target.template single_task<KernelName>(kernel);
            }

            /// @brief Runs @p kernel once as the command of @p group.
            template <typename KernelName = void, typename Kernel>
            void single_task(handler& group, const Kernel& kernel)
            {
                group.template single_task<KernelName>(kernel);
            }

            /// @brief Runs @p kernel for each item of @p extent and finishes @p reductions.
            template <typename KernelName = void, int Dimensions, typename Kernel,
                      typename... Reductions>
            void parallel_for(queue target, range<Dimensions> extent, const Kernel& kernel,
                              Reductions&&... reductions)
            {
                target.template parallel_for<KernelName>(extent, reductions..., kernel);
            }

            /// @brief Runs @p kernel for each item of @p extent as the command of @p group.
            template <typename KernelName = void, int Dimensions, typename Kernel,
                      typename... Reductions>
            void parallel_for(handler& group, range<Dimensions> extent, const Kernel& kernel,
                              Reductions&&... reductions)
            {
                group.template parallel_for<KernelName>(extent, reductions..., kernel);
            }

            /// @brief Runs @p kernel for each item of the range in @p configuration.
            template <typename KernelName = void, int Dimensions, typename Properties,
                      typename Kernel, typename... Reductions>
            void parallel_for(queue target,
                              launch_config<range<Dimensions>, Properties> configuration,
                              const Kernel& kernel, Reductions&&... reductions)
            {
                target.template parallel_for<KernelName>(configuration.launch_range(),
                                                         reductions..., kernel);
            }

            /// @brief Runs @p kernel for each item of the range in @p configuration as the command of
            /// @p group.
            template <typename KernelName = void, int Dimensions, typename Properties,
                      typename Kernel, typename... Reductions>
            void parallel_for(handler& group,
                              launch_config<range<Dimensions>, Properties> configuration,
                              const Kernel& kernel, Reductions&&... reductions)
            {
                group.template parallel_for<KernelName>(configuration.launch_range(), reductions...,
                                                        kernel);
            }

            /// @brief Runs @p kernel for each work-item of @p extent and finishes @p reductions.
            template <typename KernelName = void, int Dimensions, typename Kernel,
                      typename... Reductions>
            void nd_launch(queue target, nd_range<Dimensions> extent, const Kernel& kernel,
                           Reductions&&... reductions)
            {
                target.template parallel_for<KernelName>(extent, reductions..., kernel);
            }

            /// @brief Runs @p kernel for each work-item of @p extent as the command of @p group.
            template <typename KernelName = void, int Dimensions, typename Kernel,
                      typename... Reductions>
            void nd_launch(handler& group, nd_range<Dimensions> extent, const Kernel& kernel,
                           Reductions&&... reductions)
            {
                group.template parallel_for<KernelName>(extent, reductions..., kernel);
            }

            /// @brief Runs @p kernel for each work-item of the range in @p configuration.
            template <typename KernelName = void, int Dimensions, typename Properties,
                      typename Kernel, typename... Reductions>
            void nd_launch(queue target,
                           launch_config<nd_range<Dimensions>, Properties> configuration,
                           const Kernel& kernel, Reductions&&... reductions)
            {
                target.template parallel_for<KernelName>(configuration.launch_range(),
                                                         reductions..., kernel);
            }

            /// @brief Runs @p kernel for each work-item of the range in @p configuration as the
            /// command of @p group.
            template <typename KernelName = void, int Dimensions, typename Properties,
                      typename Kernel, typename... Reductions>
            void nd_launch(handler& group,
                           launch_config<nd_range<Dimensions>, Properties> configuration,
                           const Kernel& kernel, Reductions&&... reductions)
            {
                group.template parallel_for<KernelName>(configuration.launch_range(), reductions...,
                                                        kernel);
            }

            /// @brief Calls @p task on a thread of the host, in the order of @p target.
            template <typename Task>
            void host_task(queue target, Task&& task)
            {
                target.submit(
                    [&task](handler& group)
                    {
                        group.host_task(static_cast<Task&&>(task));
                    });
            }

            /// @brief Calls @p task on a thread of the host as the command of @p group.
            template <typename Task>
            void host_task(handler& group, Task&& task)
            {
                group.host_task(static_cast<Task&&>(task));
            }
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
