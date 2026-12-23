/**************************************************************************/
/* handler.hpp                                                            */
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
 * @file handler.hpp
 * @brief Declares the object through which a command group names its command.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <cstddef>
#include <vector>

#include <SushiSYCL/events/dependency_list.hpp>
#include <SushiSYCL/events/event.hpp>
#include <SushiSYCL/events/queue_share.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/index_space/nd_range.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/launch_options/dynamic_local.hpp>
#include <SushiSYCL/memory_spaces/local_memory_request.hpp>
#include <SushiSYCL/queues/command_slot.hpp>
#include <SushiSYCL/queues/item_shape.hpp>
#include <SushiSYCL/queues/nd_item_shape.hpp>
#include <SushiSYCL/queues/queue_commands.hpp>
#include <SushiSYCL/queues/single_task_shape.hpp>

namespace SushiSYCL::Api
{
    struct HandlerAccess;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Takes the one command of a command group and what it depends on.
         *
         * The command goes to the queue when the group's function returns, so a dependency named
         * after the command counts too.
         */
        class handler
        {
            public:
                handler(const handler&) = delete;
                handler& operator=(const handler&) = delete;
                handler(handler&&) = delete;
                handler& operator=(handler&&) = delete;
                ~handler() = default;

                /// @brief Runs the command behind the one @p earlier names.
                void depends_on(event earlier)
                {
                    dependencies_.push_back(static_cast<event&&>(earlier));
                }

                /// @brief Runs the command behind those @p earlier names.
                void depends_on(const std::vector<event>& earlier)
                {
                    dependencies_.insert(dependencies_.end(), earlier.begin(), earlier.end());
                }

                /// @brief Runs @p kernel once.
                template <typename KernelName = void, typename Kernel>
                void single_task(const Kernel& kernel)
                {
                    keep_kernel<KernelName>(SushiSYCL::Api::SingleTaskShape{}, kernel);
                }

                /// @brief Runs @p kernel for each item of @p extent.
                template <typename KernelName = void, typename Kernel>
                void parallel_for(range<1> extent, const Kernel& kernel)
                {
                    keep_kernel<KernelName>(SushiSYCL::Api::ItemShape<1>(extent), kernel);
                }

                /// @brief Runs @p kernel for each item of @p extent.
                template <typename KernelName = void, typename Kernel>
                void parallel_for(range<2> extent, const Kernel& kernel)
                {
                    keep_kernel<KernelName>(SushiSYCL::Api::ItemShape<2>(extent), kernel);
                }

                /// @brief Runs @p kernel for each item of @p extent.
                template <typename KernelName = void, typename Kernel>
                void parallel_for(range<3> extent, const Kernel& kernel)
                {
                    keep_kernel<KernelName>(SushiSYCL::Api::ItemShape<3>(extent), kernel);
                }

                /// @brief Runs @p kernel for each work-item of @p extent, group by group; the groups
                /// share the memory of the accessors made so far.
                template <typename KernelName = void, int Dimensions, typename Kernel>
                void parallel_for(nd_range<Dimensions> extent, const Kernel& kernel)
                {
                    const SushiSYCL::DynamicLocal<std::byte> local{local_memory_};
                    command_.keep(
                        [extent, kernel, local](SushiSYCL::Api::QueueCommands& queue)
                        {
                            queue.template run_kernel<KernelName>(
                                SushiSYCL::Api::NdItemShape<Dimensions>(extent), kernel, local);
                        });
                }

                /// @brief Copies @p size bytes from @p source to @p destination.
                void memcpy(void* destination, const void* source, std::size_t size)
                {
                    command_.keep(
                        [destination, source, size](SushiSYCL::Api::QueueCommands& queue)
                        {
                            queue.copy(destination, source, size);
                        });
                }

                /// @brief Copies @p count elements from @p source to @p destination.
                template <typename Element>
                void copy(const Element* source, Element* destination, std::size_t count)
                {
                    memcpy(destination, source, count * sizeof(Element));
                }

                /// @brief Writes the byte @p value to @p size bytes from @p destination on.
                void memset(void* destination, int value, std::size_t size)
                {
                    fill(destination, static_cast<unsigned char>(value), size);
                }

                /// @brief Writes @p pattern to @p count elements from @p destination on.
                template <typename Pattern>
                void fill(void* destination, const Pattern& pattern, std::size_t count)
                {
                    command_.keep(
                        [destination, pattern, count](SushiSYCL::Api::QueueCommands& queue)
                        {
                            queue.fill(static_cast<Pattern*>(destination), pattern, count);
                        });
                }

            private:
                friend struct SushiSYCL::Api::HandlerAccess;

                handler() = default;

                /// @brief Keeps the launch of a copy of @p kernel over @p shape, which has no
                /// work-groups.
                template <typename KernelName, typename Shape, typename Kernel>
                void keep_kernel(const Shape& shape, const Kernel& kernel)
                {
                    if (local_memory_ != 0)
                    {
                        throw exception(make_error_code(errc::kernel_argument),
                                        "a local_accessor needs a kernel over an nd_range");
                    }
                    command_.keep(
                        [shape, kernel](SushiSYCL::Api::QueueCommands& queue)
                        {
                            queue.template run_kernel<KernelName>(shape, kernel);
                        });
                }

                std::vector<event> dependencies_;
                SushiSYCL::Api::CommandSlot command_;
                std::size_t local_memory_ = 0;
        };
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Runs command groups for the queue.
    struct HandlerAccess
    {
            /// @brief Calls @p group with a handler, gives its command to @p queue and names it.
            template <typename CommandGroup>
            [[nodiscard]] static sycl::event submit(const QueueShare& queue, CommandGroup& group)
            {
                sycl::handler handler;
                group(handler);
                const DependencyList dependencies(handler.dependencies_);
                QueueCommands commands(queue, dependencies.view());
                handler.command_.give_to(commands);
                return commands.finish();
            }

            /// @brief Adds @p size bytes aligned to @p alignment to the local memory of @p group.
            /// @return Where they start.
            [[nodiscard]] static std::size_t reserve_local(sycl::handler& group, std::size_t size,
                                                           std::size_t alignment) noexcept
            {
                const std::size_t offset =
                    (group.local_memory_ + alignment - 1) / alignment * alignment;
                group.local_memory_ = offset + size;
                return offset;
            }
    };

    inline std::size_t reserve_local_memory(sycl::handler& group, std::size_t size,
                                            std::size_t alignment)
    {
        return HandlerAccess::reserve_local(group, size, alignment);
    }
} // namespace SushiSYCL::Api
