/**************************************************************************/
/* kernel_paths.cpp                                                       */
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
 * @file kernel_paths.cpp
 * @brief Implements the core path and the SYCL paths over an empty kernel.
 * @author Mustafa Garip
 * @see applications/benchmarks/launch/README.md
 */

#include "kernel_paths.hpp"

#include <iostream>
#include <string_view>
#include <utility>

#include <SushiSYCL/access_modes/access_mode.hpp>
#include <SushiSYCL/accessors/accessor.hpp>
#include <SushiSYCL/buffers/buffer.hpp>
#include <SushiSYCL/enqueue_functions/kernel_functions.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/index_space/nd_item.hpp>
#include <SushiSYCL/index_space/nd_range.hpp>
#include <SushiSYCL/item_shapes/nd_item_shape.hpp>
#include <SushiSYCL/kernel_entry/launch_argument.hpp>
#include <SushiSYCL/launch/launch.hpp>
#include <SushiSYCL/queues/handler.hpp>
#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/status/status.hpp>

namespace LaunchBenchmark
{
    /// @brief Does nothing, and holds one pointer to USM.
    struct EmptyKernel
    {
            int* numbers = nullptr; /**< Is what a kernel usually captures. */

            /// @brief Returns at once.
            void operator()(const sycl::nd_item<1>& /*item*/) const
            {
            }
    };

    /// @brief Does nothing, and holds one accessor.
    struct EmptyAccessorKernel
    {
            sycl::accessor<int, 1, sycl::access_mode::read_write> numbers; /**< Is unread. */

            /// @brief Returns at once.
            void operator()(const sycl::nd_item<1>& /*item*/) const
            {
            }
    };

    namespace
    {
        using GroupShape = SushiSYCL::Api::NdItemShape<1>;

        /// @brief Returns one group of @p size work-items.
        sycl::nd_range<1> one_group(std::size_t size)
        {
            return {sycl::range<1>(size), sycl::range<1>(size)};
        }

        /// @brief Launches with the direct functions.
        class CorePath final : public LaunchPath
        {
            public:
                /// @brief Launches @p extent into @p queue.
                CorePath(std::unique_ptr<CoreQueue> queue, const sycl::nd_range<1>& extent)
                    : queue_(std::move(queue)), extent_(extent)
                {
                }

                std::string_view name() const noexcept override
                {
                    return "core_launch";
                }

                bool launch() override
                {
                    return SushiSYCL::launch(*queue_, GroupShape(extent_), EmptyKernel{}) ==
                           SushiSYCL::Status::Ok;
                }

                bool wait() override
                {
                    return queue_->wait() == SushiSYCL::Status::Ok;
                }

            private:
                std::unique_ptr<CoreQueue> queue_;
                sycl::nd_range<1> extent_;
        };

        /// @brief Launches with a call of a SYCL program.
        /// @tparam Launch Takes the queue and gives it one kernel.
        template <typename Launch>
        class SyclPath final : public LaunchPath
        {
            public:
                /// @brief Calls @p launch with @p queue, and prints under @p name.
                SyclPath(std::string_view name, sycl::queue queue, Launch launch)
                    : name_(name), queue_(std::move(queue)), launch_(std::move(launch))
                {
                }

                std::string_view name() const noexcept override
                {
                    return name_;
                }

                bool launch() override
                {
                    return succeeds(
                        [this]
                        {
                            launch_(queue_);
                        });
                }

                bool wait() override
                {
                    return succeeds(
                        [this]
                        {
                            queue_.wait_and_throw();
                        });
                }

            private:
                /// @brief Returns whether @p call throws nothing, and prints what it threw.
                template <typename Call>
                bool succeeds(const Call& call) const
                {
                    try
                    {
                        call();
                        return true;
                    }
                    catch (const sycl::exception& failure)
                    {
                        std::cerr << name_ << ": " << failure.what() << '\n';
                        return false;
                    }
                }

                std::string_view name_;
                sycl::queue queue_;
                Launch launch_;
        };

        /// @brief Returns a path that prints under @p name and calls @p launch.
        template <typename Launch>
        std::unique_ptr<LaunchPath> sycl_path(std::string_view name, const sycl::queue& queue,
                                              Launch launch)
        {
            return std::make_unique<SyclPath<Launch>>(name, queue, std::move(launch));
        }
    } // namespace

    std::size_t kernel_argument_size() noexcept
    {
        return sizeof(SushiSYCL::LaunchArgument<GroupShape, EmptyKernel>);
    }

    std::unique_ptr<LaunchPath> open_core_path(std::unique_ptr<CoreQueue> queue,
                                               std::size_t group_size)
    {
        return std::make_unique<CorePath>(std::move(queue), one_group(group_size));
    }

    std::vector<std::unique_ptr<LaunchPath>> open_sycl_paths(const sycl::queue& queue,
                                                             std::size_t group_size)
    {
        const sycl::nd_range<1> extent = one_group(group_size);
        std::vector<std::unique_ptr<LaunchPath>> paths;
        paths.push_back(sycl_path("sycl_parallel_for", queue,
                                  [extent](sycl::queue& target)
                                  {
                                      target.parallel_for(extent, EmptyKernel{});
                                  }));
        paths.push_back(sycl_path("sycl_nd_launch", queue,
                                  [extent](sycl::queue& target)
                                  {
                                      sycl::ext::oneapi::experimental::nd_launch(target, extent,
                                                                                 EmptyKernel{});
                                  }));
        paths.push_back(sycl_path("sycl_submit_pointer", queue,
                                  [extent](sycl::queue& target)
                                  {
                                      target.submit(
                                          [&extent](sycl::handler& group)
                                          {
                                              group.parallel_for(extent, EmptyKernel{});
                                          });
                                  }));
        paths.push_back(sycl_path(
            "sycl_submit_accessor", queue,
            [extent,
             numbers = sycl::buffer<int, 1>(extent.get_global_range())](sycl::queue& target) mutable
            {
                target.submit(
                    [&extent, &numbers](sycl::handler& group)
                    {
                        const EmptyAccessorKernel kernel{{numbers, group, sycl::read_write}};
                        group.parallel_for(extent, kernel);
                    });
            }));
        return paths;
    }
} // namespace LaunchBenchmark
