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
#include <cstdint>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

#include <SushiSYCL/access_modes/access_mode.hpp>
#include <SushiSYCL/access_modes/access_target.hpp>
#include <SushiSYCL/accessors/accessor.hpp>
#include <SushiSYCL/accessors/accessor_parts.hpp>
#include <SushiSYCL/buffers/access_list.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/events/dependency_list.hpp>
#include <SushiSYCL/events/event.hpp>
#include <SushiSYCL/events/queue_share.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/index_space/contiguous_block.hpp>
#include <SushiSYCL/index_space/nd_range.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/item_shapes/item_shape.hpp>
#include <SushiSYCL/item_shapes/nd_item_shape.hpp>
#include <SushiSYCL/item_shapes/single_task_shape.hpp>
#include <SushiSYCL/launch_options/dynamic_local.hpp>
#include <SushiSYCL/memory_spaces/local_memory_plan.hpp>
#include <SushiSYCL/queues/command_slot.hpp>
#include <SushiSYCL/queues/copy_side.hpp>
#include <SushiSYCL/queues/graph_state.hpp>
#include <SushiSYCL/queues/held_accesses.hpp>
#include <SushiSYCL/queues/queue_access.hpp>
#include <SushiSYCL/queues/queue_commands.hpp>
#include <SushiSYCL/queues/region_fill.hpp>
#include <SushiSYCL/reduction/launch_reductions.hpp>
#include <SushiSYCL/reduction/reduction_arguments.hpp>

namespace SushiSYCL::Api
{
    struct HandlerAccess;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            struct external_semaphore;
        } // namespace ext::oneapi::experimental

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

                /// @brief Returns where the `local_accessor`s of the command get their memory.
                operator SushiSYCL::Api::LocalMemoryPlan&() noexcept
                {
                    return local_memory_;
                }

                /// @brief Returns where the accessors of the command note what they need.
                operator SushiSYCL::Api::AccessList&() noexcept
                {
                    return accesses_;
                }

                /// @brief Lets the command use @p data, an accessor made without a handler.
                template <typename DataT, int Dimensions, access_mode Mode, target Target,
                          access::placeholder IsPlaceholder>
                void require(accessor<DataT, Dimensions, Mode, Target, IsPlaceholder> data)
                {
                    SushiSYCL::Api::AccessorParts::require(accesses_, data);
                }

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
                    const SushiSYCL::DynamicLocal<std::byte> local{local_memory_.size()};
                    keep_function(
                        kernel,
                        [extent, local](SushiSYCL::Api::QueueCommands& queue, const Kernel& bound)
                        {
                            queue.template run_kernel<KernelName>(
                                SushiSYCL::Api::NdItemShape<Dimensions>(extent), bound, local);
                        });
                }

                /// @brief Runs a kernel for each item of @p extent and reduces.
                /// @param rest One or more objects of `sycl::reduction`, and then the kernel, which
                /// takes a `reducer&` for each of them behind the item.
                template <typename KernelName = void, int Dimensions, typename... Rest,
                          std::enable_if_t<SushiSYCL::Api::takes_reductions_v<Rest...>, int> = 0>
                void parallel_for(range<Dimensions> extent, const Rest&... rest)
                {
                    refuse_local_memory();
                    keep_reductions<KernelName>(extent, rest...);
                }

                /// @brief Runs a kernel for each work-item of @p extent, group by group, and reduces.
                /// @param rest As for a `range`.
                template <typename KernelName = void, int Dimensions, typename... Rest,
                          std::enable_if_t<SushiSYCL::Api::takes_reductions_v<Rest...>, int> = 0>
                void parallel_for(nd_range<Dimensions> extent, const Rest&... rest)
                {
                    keep_reductions<KernelName>(extent, rest...);
                }

                /**
                 * @brief Calls a copy of @p task on a thread of the host.
                 *
                 * The task may give commands and wait for others, but not for a command behind
                 * itself, which throws. What it throws goes to the `async_handler`, and the commands
                 * behind it run. It holds a placeholder accessor itself, not by a pointer.
                 */
                template <typename Task,
                          std::enable_if_t<std::is_invocable_v<std::decay_t<Task>&>, int> = 0>
                void host_task(Task&& task)
                {
                    refuse_local_memory();
                    using Kept = std::decay_t<Task>;
                    keep_function(Kept(static_cast<Task&&>(task)),
                                  [](SushiSYCL::Api::QueueCommands& queue, Kept& bound)
                                  {
                                      queue.run_on_host(std::move(bound));
                                  });
                }

                /// @brief Holds the commands that follow in the queue until those before have ended.
                void ext_oneapi_barrier()
                {
                    command_.keep(
                        [](SushiSYCL::Api::QueueCommands& queue)
                        {
                            queue.block(SushiSYCL::Api::BarrierKind::BehindEverything);
                        });
                }

                /// @brief Holds the commands that follow in the queue until those @p earlier names, and
                /// those the group depends on, have ended; without any it holds nothing.
                void ext_oneapi_barrier(const std::vector<event>& earlier)
                {
                    depends_on(earlier);
                    command_.keep(
                        [](SushiSYCL::Api::QueueCommands& queue)
                        {
                            if (queue.dependencies().count != 0)
                            {
                                queue.block(SushiSYCL::Api::BarrierKind::BehindDependencies);
                            }
                        });
                }

                /// @brief Holds the commands that follow in the queue until @p semaphore is signalled,
                /// and resets it. The module `extension/imported_resources` defines this function and
                /// the next three.
                void ext_oneapi_wait_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore);

                /// @brief Holds the commands that follow in the queue until @p semaphore, which
                /// counts, has reached @p value.
                void ext_oneapi_wait_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value);

                /// @brief Signals @p semaphore when the commands before have ended.
                void ext_oneapi_signal_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore);

                /// @brief Sets @p semaphore, which counts, to @p value when the commands before have
                /// ended.
                void ext_oneapi_signal_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value);

                /// @brief Launches @p graph; the module `extension/oneapi_graph` defines this function.
                void ext_oneapi_graph(ext::oneapi::experimental::command_graph<
                                      ext::oneapi::experimental::graph_state::executable>& graph);

                /// @brief Copies @p size bytes from @p source to @p destination.
                void memcpy(void* destination, const void* source, std::size_t size)
                {
                    command_.keep(
                        [destination, source, size](SushiSYCL::Api::QueueCommands& queue)
                        {
                            queue.copy(destination, source, size);
                        });
                }

                /// @brief Announces that the device will use the memory; no device moves it ahead, so the
                /// command ends with those it depends on.
                void prefetch(void* /*memory*/, std::size_t /*size*/)
                {
                    keep_nothing();
                }

                /// @brief Describes the use of the memory by a number of the backend; no backend acts on
                /// it, so the command ends with those it depends on.
                void mem_advise(void* /*memory*/, std::size_t /*size*/, int /*advice*/)
                {
                    keep_nothing();
                }

                /// @brief Copies @p count elements from @p source to @p destination.
                template <typename Element>
                void copy(const Element* source, Element* destination, std::size_t count)
                {
                    memcpy(destination, source, count * sizeof(Element));
                }

                /**
                 * @brief Copies the bytes of @p source to the first ones of @p destination.
                 *
                 * One of them may be a pointer, or a `std::shared_ptr`, which the copy then shares.
                 * @throws exception with `errc::invalid` when the destination is an accessor with
                 *         fewer bytes than the source.
                 */
                template <typename Source, typename Destination,
                          std::enable_if_t<SushiSYCL::Api::is_accessor_v<Source> ||
                                               SushiSYCL::Api::is_accessor_v<Destination>,
                                           int> = 0>
                void copy(Source source, Destination destination)
                {
                    using From = SushiSYCL::Api::CopySide<Source>;
                    using To = SushiSYCL::Api::CopySide<Destination>;
                    static_assert(From::K_CAN_READ, "The accessor a copy starts from reads.");
                    static_assert(To::K_CAN_WRITE, "A copy goes to an accessor that writes or to "
                                                   "elements that are not const.");
                    const std::size_t size = size_of_copy(source, destination);
                    command_.keep(
                        [this, source, destination, size](SushiSYCL::Api::QueueCommands& queue)
                        {
                            queue.copy_rows(
                                To::first(accesses_, destination), To::rows(destination, size),
                                From::first(accesses_, source), From::rows(source, size));
                            From::hold(queue, source);
                            To::hold(queue, destination);
                        });
                }

                /// @brief Makes what the host has of the buffer behind @p data current.
                template <typename DataT, int Dimensions, access_mode Mode, target Target,
                          access::placeholder IsPlaceholder>
                void update_host(accessor<DataT, Dimensions, Mode, Target, IsPlaceholder> data)
                {
                    accesses_.move_to_host(SushiSYCL::Api::AccessorParts::data_in(accesses_, data));
                    keep_nothing();
                }

                /// @brief Writes @p value to each element of @p destination.
                template <typename DataT, int Dimensions, access_mode Mode, target Target,
                          access::placeholder IsPlaceholder>
                void fill(accessor<DataT, Dimensions, Mode, Target, IsPlaceholder> destination,
                          const DataT& value)
                {
                    static_assert(SushiSYCL::Api::is_writing_mode_v<Mode>,
                                  "The accessor a fill goes to writes.");
                    command_.keep(
                        [this, destination, value](SushiSYCL::Api::QueueCommands& queue)
                        {
                            write(queue, destination, value);
                        });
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

                /// @brief Is for a command of @p queue, whose device is @p target; both outlive it.
                handler(SushiSYCL::Api::SharedQueue& queue, const device& target) noexcept
                    : accesses_(queue, target)
                {
                }

                /// @brief Keeps a command that does @p use.
                void keep_semaphore(const SushiSYCL::Api::SemaphoreUse& use)
                {
                    command_.keep(
                        [use](SushiSYCL::Api::QueueCommands& queue)
                        {
                            queue.use_semaphore(use);
                        });
                }

                /// @brief Keeps a command that has no work.
                void keep_nothing()
                {
                    command_.keep(
                        [](SushiSYCL::Api::QueueCommands& /*queue*/)
                        {
                        });
                }

                /// @brief Keeps @p function until @p give gets it with the queue; its placeholder
                /// accessors have their addresses by then.
                template <typename Function, typename Give>
                void keep_function(Function function, const Give& give)
                {
                    command_.keep(
                        [this, bound = std::move(function),
                         give](SushiSYCL::Api::QueueCommands& queue) mutable
                        {
                            accesses_.replace_stand_ins(std::addressof(bound), sizeof(bound));
                            give(queue, bound);
                        });
                }

                /// @brief Keeps the launch of a copy of @p kernel over @p shape, which has no
                /// work-groups.
                template <typename KernelName, typename Shape, typename Kernel>
                void keep_kernel(const Shape& shape, const Kernel& kernel)
                {
                    refuse_local_memory();
                    keep_function(kernel,
                                  [shape](SushiSYCL::Api::QueueCommands& queue, const Kernel& bound)
                                  {
                                      queue.template run_kernel<KernelName>(shape, bound);
                                  });
                }

                /// @brief Keeps the launch of a kernel over @p extent that finishes reductions.
                template <typename KernelName, typename Extent, typename... Rest>
                void keep_reductions(const Extent& extent, const Rest&... rest)
                {
                    const SushiSYCL::DynamicLocal<std::byte> local{local_memory_.size()};
                    SushiSYCL::Api::with_kernel_and_terms(
                        [this, &extent, &local](const auto& kernel, const auto& terms)
                        {
                            this->keep_function(
                                kernel,
                                [extent, terms, local](SushiSYCL::Api::QueueCommands& queue,
                                                       const auto& bound)
                                {
                                    SushiSYCL::Api::launch_reductions<KernelName>(
                                        queue, extent, bound, terms, local);
                                });
                        },
                        rest...);
                }

                /// @brief Writes @p value to each element of @p destination.
                template <typename Accessor, typename Value>
                void write(SushiSYCL::Api::QueueCommands& queue, const Accessor& destination,
                           const Value& value) const
                {
                    using Parts = SushiSYCL::Api::AccessorParts;
                    const auto& extent = Parts::extent_of(destination);
                    const auto& shape = Parts::shape_of(destination);
                    Value* const first = Parts::first_in(accesses_, destination);
                    constexpr int K_DIMENSIONS =
                        std::remove_reference_t<decltype(shape)>::dimensions;
                    // One dimension has no gaps, so a source without kernels can fill it.
                    if constexpr (K_DIMENSIONS > 1)
                    {
                        if (!SushiSYCL::Api::is_contiguous_block(shape, extent))
                        {
                            using Fill = SushiSYCL::Api::RegionFill<Value, K_DIMENSIONS>;
                            queue.run_unlisted(SushiSYCL::Api::ItemShape<K_DIMENSIONS>(shape),
                                               Fill{first, extent, value});
                            return;
                        }
                    }
                    queue.fill(first, value, destination.size());
                }

                /// @brief Returns how many bytes a copy from @p source to @p destination has.
                template <typename Source, typename Destination>
                [[nodiscard]] static std::size_t size_of_copy(const Source& source,
                                                              const Destination& destination)
                {
                    if constexpr (!SushiSYCL::Api::is_accessor_v<Source>)
                    {
                        return destination.byte_size();
                    }
                    else
                    {
                        if constexpr (SushiSYCL::Api::is_accessor_v<Destination>)
                        {
                            if (destination.byte_size() < source.byte_size())
                            {
                                throw exception(
                                    make_error_code(errc::invalid),
                                    "the accessor a copy goes to is smaller than its source");
                            }
                        }
                        return source.byte_size();
                    }
                }

                /// @brief Throws when the group has made a `local_accessor` with elements.
                void refuse_local_memory() const
                {
                    if (local_memory_.size() != 0)
                    {
                        throw exception(make_error_code(errc::kernel_argument),
                                        "a local_accessor needs a kernel over an nd_range");
                    }
                }

                std::vector<event> dependencies_;
                SushiSYCL::Api::CommandSlot command_;
                SushiSYCL::Api::LocalMemoryPlan local_memory_;
                SushiSYCL::Api::AccessList accesses_;
        };
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Runs command groups for the queue.
    struct HandlerAccess
    {
            /// @brief Calls @p group with a handler, gives its command to @p queue, whose device is
            /// @p target, and names it.
            template <typename CommandGroup>
            [[nodiscard]] static sycl::event submit(const QueueShare& queue,
                                                    const sycl::device& target, CommandGroup& group)
            {
                sycl::handler handler(*queue.get(), target);
                group(handler);
                const DependencyList dependencies(handler.dependencies_);
                QueueCommands commands(queue, dependencies.view());
                const HeldAccesses held(*queue.get(), handler.accesses_, commands);
                handler.command_.give_to(commands);
                return commands.finish();
            }
    };
} // namespace SushiSYCL::Api
