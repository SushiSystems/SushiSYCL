/**************************************************************************/
/* queue.hpp                                                              */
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
 * @file queue.hpp
 * @brief Declares the queue a program gives its commands to.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

#include <SushiSYCL/access_modes/access_mode.hpp>
#include <SushiSYCL/access_modes/access_target.hpp>
#include <SushiSYCL/accessors/accessor.hpp>
#include <SushiSYCL/accessors/accessor_parts.hpp>
#include <SushiSYCL/devices/backend.hpp>
#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/context_access.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/devices/device_selector.hpp>
#include <SushiSYCL/events/dependency_list.hpp>
#include <SushiSYCL/events/event.hpp>
#include <SushiSYCL/events/queue_share.hpp>
#include <SushiSYCL/events/shared_queue_access.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/exception_list.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/index_space/nd_range.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/item_shapes/item_shape.hpp>
#include <SushiSYCL/item_shapes/nd_item_shape.hpp>
#include <SushiSYCL/item_shapes/single_task_shape.hpp>
#include <SushiSYCL/properties/property_list.hpp>
#include <SushiSYCL/queues/failure_handler.hpp>
#include <SushiSYCL/queues/graph_state.hpp>
#include <SushiSYCL/queues/handler.hpp>
#include <SushiSYCL/queues/queue_access.hpp>
#include <SushiSYCL/queues/queue_commands.hpp>
#include <SushiSYCL/queues/queue_properties.hpp>
#include <SushiSYCL/reduction/launch_reductions.hpp>
#include <SushiSYCL/reduction/reduction_arguments.hpp>

/// @brief Says that queues have the barriers of the oneAPI extension.
#define SYCL_EXT_ONEAPI_ENQUEUE_BARRIER 1

namespace SushiSYCL::Api
{
    struct QueueAccess;

    /// @brief Marks a question to a queue: a type with `return_type` and `read(queue)`.
    struct QueueQuestion
    {
    };

    /// @brief Is true for a callable that rates devices.
    template <typename Candidate>
    inline constexpr bool is_device_selector_v =
        std::is_invocable_r_v<int, const Candidate&, const sycl::device&>;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Gives commands to one device; copies share the queue, and any thread may use it.
        class queue
        {
            public:
                /// @brief Is a queue of the default device.
                explicit queue(const property_list& properties = {})
                    : queue(device(), async_handler(), properties)
                {
                }

                /// @brief Is a queue of the default device; @p handler takes its failures.
                explicit queue(const async_handler& handler, const property_list& properties = {})
                    : queue(device(), handler, properties)
                {
                }

                /// @brief Is a queue of the device @p selector rates highest.
                template <
                    typename DeviceSelector,
                    std::enable_if_t<SushiSYCL::Api::is_device_selector_v<DeviceSelector>, int> = 0>
                explicit queue(const DeviceSelector& selector, const property_list& properties = {})
                    : queue(device(selector), async_handler(), properties)
                {
                }

                /// @brief Is a queue of the device @p selector rates highest; @p handler takes its
                /// failures.
                template <
                    typename DeviceSelector,
                    std::enable_if_t<SushiSYCL::Api::is_device_selector_v<DeviceSelector>, int> = 0>
                explicit queue(const DeviceSelector& selector, const async_handler& handler,
                               const property_list& properties = {})
                    : queue(device(selector), handler, properties)
                {
                }

                /// @brief Is a queue of @p target.
                explicit queue(const device& target, const property_list& properties = {})
                    : queue(target, async_handler(), properties)
                {
                }

                /// @brief Is a queue of @p target; @p handler takes its failures.
                explicit queue(const device& target, const async_handler& handler,
                               const property_list& properties = {})
                    : queue(context(target), target, handler, properties)
                {
                }

                /// @brief Is a queue of the device of @p owner that @p selector rates highest.
                template <
                    typename DeviceSelector,
                    std::enable_if_t<SushiSYCL::Api::is_device_selector_v<DeviceSelector>, int> = 0>
                explicit queue(const context& owner, const DeviceSelector& selector,
                               const property_list& properties = {})
                    : queue(owner, device(selector), async_handler(), properties)
                {
                }

                /// @brief Is a queue of the device of @p owner that @p selector rates highest;
                /// @p handler takes its failures.
                template <
                    typename DeviceSelector,
                    std::enable_if_t<SushiSYCL::Api::is_device_selector_v<DeviceSelector>, int> = 0>
                explicit queue(const context& owner, const DeviceSelector& selector,
                               const async_handler& handler, const property_list& properties = {})
                    : queue(owner, device(selector), handler, properties)
                {
                }

                /// @brief Is a queue of @p target, a device of @p owner.
                explicit queue(const context& owner, const device& target,
                               const property_list& properties = {})
                    : queue(owner, target, async_handler(), properties)
                {
                }

                /// @brief Is a queue of @p target, a device of @p owner; @p handler takes its
                /// failures.
                /// @throws sycl::exception with `errc::invalid` for a device of another context, and
                /// with `errc::feature_not_supported` for profiling on a device without a clock.
                explicit queue(const context& owner, const device& target,
                               const async_handler& handler, const property_list& properties = {})
                {
                    if (!SushiSYCL::Api::ContextAccess::holds(owner, target))
                    {
                        throw exception(make_error_code(errc::invalid),
                                        "the device of a queue belongs to its context");
                    }
                    if (properties.has_property<property::queue::enable_profiling>() &&
                        !target.has(aspect::queue_profiling))
                    {
                        throw exception(make_error_code(errc::feature_not_supported),
                                        "the device cannot tell when a command ran");
                    }
                    auto failures =
                        std::make_unique<SushiSYCL::Api::FailureHandler>(owner, handler);
                    SushiSYCL::Api::SharedQueue* shared = nullptr;
                    SushiSYCL::Api::require(
                        SushiSYCL::Api::create_queue(
                            SushiSYCL::Api::DeviceAccess::handle_of(target),
                            {properties.has_property<property::queue::in_order>(),
                             properties.has_property<property::queue::enable_profiling>()},
                            SushiSYCL::Api::FailureHandler::callbacks_of(failures.get()), shared),
                        "a new queue");
                    static_cast<void>(failures.release());
                    record_ = std::make_shared<const Record>(
                        Record{owner, target, properties, SushiSYCL::Api::QueueShare(shared)});
                }

                /// @brief Returns the backend of the device.
                [[nodiscard]] backend get_backend() const noexcept
                {
                    return record_->target.get_backend();
                }

                /// @brief Returns the context of the queue.
                [[nodiscard]] context get_context() const
                {
                    return record_->owner;
                }

                /// @brief Returns the device of the queue.
                [[nodiscard]] device get_device() const
                {
                    return record_->target;
                }

                /// @brief Returns whether the commands run one after the other.
                [[nodiscard]] bool is_in_order() const noexcept
                {
                    return has_property<property::queue::in_order>();
                }

                /// @brief Answers @p Param.
                template <typename Param>
                [[nodiscard]] typename Param::return_type get_info() const
                {
                    static_assert(std::is_base_of_v<SushiSYCL::Api::QueueQuestion, Param>,
                                  "A queue answers the descriptors of info::queue.");
                    return Param::read(*this);
                }

                /// @brief Returns whether the queue was made with a @p Property.
                template <typename Property>
                [[nodiscard]] bool has_property() const noexcept
                {
                    return record_->properties.template has_property<Property>();
                }

                /// @brief Returns the @p Property the queue was made with.
                /// @throws sycl::exception with `errc::invalid` without one.
                template <typename Property>
                [[nodiscard]] Property get_property() const
                {
                    if (!has_property<Property>())
                    {
                        throw exception(make_error_code(errc::invalid),
                                        "the queue has no such property");
                    }
                    return record_->properties.template get_property<Property>();
                }

                /// @brief Calls @p group with a handler and gives the queue the command it names.
                template <typename CommandGroup>
                event submit(CommandGroup&& group)
                {
                    return SushiSYCL::Api::HandlerAccess::submit(record_->share, record_->target,
                                                                 group);
                }

                /// @brief Holds the commands that follow until those before have ended.
                /// @return An event that ends with those before.
                event ext_oneapi_submit_barrier()
                {
                    return block({}, SushiSYCL::Api::BarrierKind::BehindEverything);
                }

                /// @brief Holds the commands that follow until those @p earlier names have ended;
                /// without a name it holds nothing.
                /// @return An event that ends with those @p earlier names.
                event ext_oneapi_submit_barrier(const std::vector<event>& earlier)
                {
                    if (earlier.empty())
                    {
                        return end_behind({});
                    }
                    return block(List(earlier), SushiSYCL::Api::BarrierKind::BehindDependencies);
                }

                /// @brief Waits for @p semaphore as the function of the handler does. The module
                /// `extension/imported_resources` defines these twelve functions.
                event ext_oneapi_wait_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore);

                /// @brief Waits for @p semaphore as the function of the handler does behind @p earlier.
                event ext_oneapi_wait_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore, event earlier);

                /// @brief Waits for @p semaphore as the function of the handler does behind @p earlier.
                event ext_oneapi_wait_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore,
                    const std::vector<event>& earlier);

                /// @brief Waits for @p value of @p semaphore as the function of the handler does.
                event ext_oneapi_wait_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value);

                /// @brief Waits for @p value of @p semaphore as the function of the handler does behind @p earlier.
                event ext_oneapi_wait_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value,
                    event earlier);

                /// @brief Waits for @p value of @p semaphore as the function of the handler does behind @p earlier.
                event ext_oneapi_wait_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value,
                    const std::vector<event>& earlier);

                /// @brief Signals @p semaphore as the function of the handler does.
                event ext_oneapi_signal_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore);

                /// @brief Signals @p semaphore as the function of the handler does behind @p earlier.
                event ext_oneapi_signal_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore, event earlier);

                /// @brief Signals @p semaphore as the function of the handler does behind @p earlier.
                event ext_oneapi_signal_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore,
                    const std::vector<event>& earlier);

                /// @brief Sets @p semaphore to @p value as the function of the handler does.
                event ext_oneapi_signal_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value);

                /// @brief Sets @p semaphore to @p value as the function of the handler does behind @p earlier.
                event ext_oneapi_signal_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value,
                    event earlier);

                /// @brief Sets @p semaphore to @p value as the function of the handler does behind @p earlier.
                event ext_oneapi_signal_external_semaphore(
                    ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value,
                    const std::vector<event>& earlier);

                /// @brief Launches @p graph. The module `extension/oneapi_graph` defines this function
                /// and the next two.
                event ext_oneapi_graph(ext::oneapi::experimental::command_graph<
                                       ext::oneapi::experimental::graph_state::executable>& graph);

                /// @brief Launches @p graph behind @p earlier.
                event
                ext_oneapi_graph(ext::oneapi::experimental::command_graph<
                                     ext::oneapi::experimental::graph_state::executable>& graph,
                                 event earlier);

                /// @brief Launches @p graph behind @p earlier.
                event
                ext_oneapi_graph(ext::oneapi::experimental::command_graph<
                                     ext::oneapi::experimental::graph_state::executable>& graph,
                                 const std::vector<event>& earlier);

                /// @brief Blocks the calling thread until every command of the queue has ended.
                void wait()
                {
                    SushiSYCL::Api::require(SushiSYCL::Api::wait_for_queue(*record_->share.get()),
                                            "the wait for a queue");
                }

                /// @brief Waits as `wait` does, then hands the failures to the handler.
                void wait_and_throw()
                {
                    wait();
                    throw_asynchronous();
                }

                /// @brief Hands the failures known by now to the handler.
                void throw_asynchronous()
                {
                    SushiSYCL::Api::report_failures(*record_->share.get());
                }

                /// @brief Runs @p kernel once.
                template <typename KernelName = void, typename Kernel>
                event single_task(const Kernel& kernel)
                {
                    return run<KernelName>({}, SushiSYCL::Api::SingleTaskShape{}, kernel);
                }

                /// @brief Runs @p kernel once, behind @p earlier.
                template <typename KernelName = void, typename Kernel>
                event single_task(event earlier, const Kernel& kernel)
                {
                    return run<KernelName>(List(earlier), SushiSYCL::Api::SingleTaskShape{},
                                           kernel);
                }

                /// @brief Runs @p kernel once, behind @p earlier.
                template <typename KernelName = void, typename Kernel>
                event single_task(const std::vector<event>& earlier, const Kernel& kernel)
                {
                    return run<KernelName>(List(earlier), SushiSYCL::Api::SingleTaskShape{},
                                           kernel);
                }

                /// @brief Runs @p kernel for each item of @p extent.
                template <typename KernelName = void, typename Kernel>
                event parallel_for(range<1> extent, const Kernel& kernel)
                {
                    return run<KernelName>({}, SushiSYCL::Api::ItemShape<1>(extent), kernel);
                }

                /// @brief Runs @p kernel for each item of @p extent.
                template <typename KernelName = void, typename Kernel>
                event parallel_for(range<2> extent, const Kernel& kernel)
                {
                    return run<KernelName>({}, SushiSYCL::Api::ItemShape<2>(extent), kernel);
                }

                /// @brief Runs @p kernel for each item of @p extent.
                template <typename KernelName = void, typename Kernel>
                event parallel_for(range<3> extent, const Kernel& kernel)
                {
                    return run<KernelName>({}, SushiSYCL::Api::ItemShape<3>(extent), kernel);
                }

                /// @brief Runs @p kernel for each item of @p extent, behind @p earlier.
                template <typename KernelName = void, typename Kernel>
                event parallel_for(range<1> extent, event earlier, const Kernel& kernel)
                {
                    return run<KernelName>(List(earlier), SushiSYCL::Api::ItemShape<1>(extent),
                                           kernel);
                }

                /// @brief Runs @p kernel for each item of @p extent, behind @p earlier.
                template <typename KernelName = void, typename Kernel>
                event parallel_for(range<2> extent, event earlier, const Kernel& kernel)
                {
                    return run<KernelName>(List(earlier), SushiSYCL::Api::ItemShape<2>(extent),
                                           kernel);
                }

                /// @brief Runs @p kernel for each item of @p extent, behind @p earlier.
                template <typename KernelName = void, typename Kernel>
                event parallel_for(range<3> extent, event earlier, const Kernel& kernel)
                {
                    return run<KernelName>(List(earlier), SushiSYCL::Api::ItemShape<3>(extent),
                                           kernel);
                }

                /// @brief Runs @p kernel for each item of @p extent, behind @p earlier.
                template <typename KernelName = void, typename Kernel>
                event parallel_for(range<1> extent, const std::vector<event>& earlier,
                                   const Kernel& kernel)
                {
                    return run<KernelName>(List(earlier), SushiSYCL::Api::ItemShape<1>(extent),
                                           kernel);
                }

                /// @brief Runs @p kernel for each item of @p extent, behind @p earlier.
                template <typename KernelName = void, typename Kernel>
                event parallel_for(range<2> extent, const std::vector<event>& earlier,
                                   const Kernel& kernel)
                {
                    return run<KernelName>(List(earlier), SushiSYCL::Api::ItemShape<2>(extent),
                                           kernel);
                }

                /// @brief Runs @p kernel for each item of @p extent, behind @p earlier.
                template <typename KernelName = void, typename Kernel>
                event parallel_for(range<3> extent, const std::vector<event>& earlier,
                                   const Kernel& kernel)
                {
                    return run<KernelName>(List(earlier), SushiSYCL::Api::ItemShape<3>(extent),
                                           kernel);
                }

                /// @brief Runs @p kernel for each work-item of @p extent, group by group.
                template <typename KernelName = void, int Dimensions, typename Kernel>
                event parallel_for(nd_range<Dimensions> extent, const Kernel& kernel)
                {
                    return run<KernelName>({}, SushiSYCL::Api::NdItemShape<Dimensions>(extent),
                                           kernel);
                }

                /// @brief Runs @p kernel for each work-item of @p extent, behind @p earlier.
                template <typename KernelName = void, int Dimensions, typename Kernel>
                event parallel_for(nd_range<Dimensions> extent, event earlier, const Kernel& kernel)
                {
                    return run<KernelName>(List(earlier),
                                           SushiSYCL::Api::NdItemShape<Dimensions>(extent), kernel);
                }

                /// @brief Runs @p kernel for each work-item of @p extent, behind @p earlier.
                template <typename KernelName = void, int Dimensions, typename Kernel>
                event parallel_for(nd_range<Dimensions> extent, const std::vector<event>& earlier,
                                   const Kernel& kernel)
                {
                    return run<KernelName>(List(earlier),
                                           SushiSYCL::Api::NdItemShape<Dimensions>(extent), kernel);
                }

                /// @brief Runs a kernel for each item of @p extent and reduces.
                /// @param rest One or more objects of `sycl::reduction`, and then the kernel.
                template <typename KernelName = void, int Dimensions, typename... Rest,
                          std::enable_if_t<SushiSYCL::Api::takes_reductions_v<Rest...>, int> = 0>
                event parallel_for(range<Dimensions> extent, const Rest&... rest)
                {
                    return reduce<KernelName>({}, extent, rest...);
                }

                /// @brief Runs a kernel for each item of @p extent and reduces, behind @p earlier.
                /// @param rest One or more objects of `sycl::reduction`, and then the kernel.
                template <typename KernelName = void, int Dimensions, typename... Rest,
                          std::enable_if_t<SushiSYCL::Api::takes_reductions_v<Rest...>, int> = 0>
                event parallel_for(range<Dimensions> extent, event earlier, const Rest&... rest)
                {
                    return reduce<KernelName>(List(earlier), extent, rest...);
                }

                /// @brief Runs a kernel for each item of @p extent and reduces, behind @p earlier.
                /// @param rest One or more objects of `sycl::reduction`, and then the kernel.
                template <typename KernelName = void, int Dimensions, typename... Rest,
                          std::enable_if_t<SushiSYCL::Api::takes_reductions_v<Rest...>, int> = 0>
                event parallel_for(range<Dimensions> extent, const std::vector<event>& earlier,
                                   const Rest&... rest)
                {
                    return reduce<KernelName>(List(earlier), extent, rest...);
                }

                /// @brief Runs a kernel for each work-item of @p extent and reduces.
                /// @param rest One or more objects of `sycl::reduction`, and then the kernel.
                template <typename KernelName = void, int Dimensions, typename... Rest,
                          std::enable_if_t<SushiSYCL::Api::takes_reductions_v<Rest...>, int> = 0>
                event parallel_for(nd_range<Dimensions> extent, const Rest&... rest)
                {
                    return reduce<KernelName>({}, extent, rest...);
                }

                /// @brief Runs a kernel for each work-item of @p extent and reduces, behind @p earlier.
                /// @param rest One or more objects of `sycl::reduction`, and then the kernel.
                template <typename KernelName = void, int Dimensions, typename... Rest,
                          std::enable_if_t<SushiSYCL::Api::takes_reductions_v<Rest...>, int> = 0>
                event parallel_for(nd_range<Dimensions> extent, event earlier, const Rest&... rest)
                {
                    return reduce<KernelName>(List(earlier), extent, rest...);
                }

                /// @brief Runs a kernel for each work-item of @p extent and reduces, behind @p earlier.
                /// @param rest One or more objects of `sycl::reduction`, and then the kernel.
                template <typename KernelName = void, int Dimensions, typename... Rest,
                          std::enable_if_t<SushiSYCL::Api::takes_reductions_v<Rest...>, int> = 0>
                event parallel_for(nd_range<Dimensions> extent, const std::vector<event>& earlier,
                                   const Rest&... rest)
                {
                    return reduce<KernelName>(List(earlier), extent, rest...);
                }

                /// @brief Copies @p size bytes from @p source to @p destination.
                event memcpy(void* destination, const void* source, std::size_t size)
                {
                    return copy_bytes({}, destination, source, size);
                }

                /// @brief Copies @p size bytes, behind @p earlier.
                event memcpy(void* destination, const void* source, std::size_t size, event earlier)
                {
                    return copy_bytes(List(earlier), destination, source, size);
                }

                /// @brief Copies @p size bytes, behind @p earlier.
                event memcpy(void* destination, const void* source, std::size_t size,
                             const std::vector<event>& earlier)
                {
                    return copy_bytes(List(earlier), destination, source, size);
                }

                /// @brief Announces that the device will use the memory; no device moves
                /// them ahead, so the command ends with those before.
                event prefetch(void* /*memory*/, std::size_t /*size*/)
                {
                    return end_behind({});
                }

                /// @brief Announces the use of the memory behind @p earlier.
                event prefetch(void* /*memory*/, std::size_t /*size*/, event earlier)
                {
                    return end_behind(List(earlier));
                }

                /// @brief Announces the use of the memory behind @p earlier.
                event prefetch(void* /*memory*/, std::size_t /*size*/,
                               const std::vector<event>& earlier)
                {
                    return end_behind(List(earlier));
                }

                /// @brief Describes the use of the memory by a number of the backend;
                /// no backend acts on it, so the command ends with those before.
                event mem_advise(void* /*memory*/, std::size_t /*size*/, int /*advice*/)
                {
                    return end_behind({});
                }

                /// @brief Describes the use of the memory behind @p earlier.
                event mem_advise(void* /*memory*/, std::size_t /*size*/, int /*advice*/,
                                 event earlier)
                {
                    return end_behind(List(earlier));
                }

                /// @brief Describes the use of the memory behind @p earlier.
                event mem_advise(void* /*memory*/, std::size_t /*size*/, int /*advice*/,
                                 const std::vector<event>& earlier)
                {
                    return end_behind(List(earlier));
                }

                /// @brief Copies @p count elements from @p source to @p destination.
                template <typename Element>
                event copy(const Element* source, Element* destination, std::size_t count)
                {
                    return copy_bytes({}, destination, source, count * sizeof(Element));
                }

                /// @brief Copies @p count elements, behind @p earlier.
                template <typename Element>
                event copy(const Element* source, Element* destination, std::size_t count,
                           event earlier)
                {
                    return copy_bytes(List(earlier), destination, source, count * sizeof(Element));
                }

                /// @brief Copies @p count elements, behind @p earlier.
                template <typename Element>
                event copy(const Element* source, Element* destination, std::size_t count,
                           const std::vector<event>& earlier)
                {
                    return copy_bytes(List(earlier), destination, source, count * sizeof(Element));
                }

                /**
                 * @brief Copies between two accessors, or one and a pointer or `std::shared_ptr`, as
                 *        `handler::copy` does.
                 *
                 * The command requires the accessors, so they can be placeholders.
                 */
                template <typename Source, typename Destination,
                          std::enable_if_t<SushiSYCL::Api::is_accessor_v<Source> ||
                                               SushiSYCL::Api::is_accessor_v<Destination>,
                                           int> = 0>
                event copy(Source source, Destination destination)
                {
                    return submit(
                        [&source, &destination](handler& group)
                        {
                            require_accessor(group, source);
                            require_accessor(group, destination);
                            group.copy(source, destination);
                        });
                }

                /// @brief Makes what the host has of the buffer behind @p data, which may be a
                /// placeholder, current.
                template <typename DataT, int Dimensions, access_mode Mode, target Target,
                          access::placeholder IsPlaceholder>
                event update_host(accessor<DataT, Dimensions, Mode, Target, IsPlaceholder> data)
                {
                    return submit(
                        [&data](handler& group)
                        {
                            group.require(data);
                            group.update_host(data);
                        });
                }

                /// @brief Writes @p value to each element of @p destination, which may be a
                /// placeholder.
                template <typename DataT, int Dimensions, access_mode Mode, target Target,
                          access::placeholder IsPlaceholder>
                event fill(accessor<DataT, Dimensions, Mode, Target, IsPlaceholder> destination,
                           const DataT& value)
                {
                    return submit(
                        [&destination, &value](handler& group)
                        {
                            group.require(destination);
                            group.fill(destination, value);
                        });
                }

                /// @brief Writes the byte @p value to @p size bytes from @p destination on.
                event memset(void* destination, int value, std::size_t size)
                {
                    return write({}, destination, static_cast<unsigned char>(value), size);
                }

                /// @brief Writes a byte over and over, behind @p earlier.
                event memset(void* destination, int value, std::size_t size, event earlier)
                {
                    return write(List(earlier), destination, static_cast<unsigned char>(value),
                                 size);
                }

                /// @brief Writes a byte over and over, behind @p earlier.
                event memset(void* destination, int value, std::size_t size,
                             const std::vector<event>& earlier)
                {
                    return write(List(earlier), destination, static_cast<unsigned char>(value),
                                 size);
                }

                /// @brief Writes @p pattern to @p count elements from @p destination on.
                template <typename Pattern>
                event fill(void* destination, const Pattern& pattern, std::size_t count)
                {
                    return write({}, destination, pattern, count);
                }

                /// @brief Writes @p pattern over and over, behind @p earlier.
                template <typename Pattern>
                event fill(void* destination, const Pattern& pattern, std::size_t count,
                           event earlier)
                {
                    return write(List(earlier), destination, pattern, count);
                }

                /// @brief Writes @p pattern over and over, behind @p earlier.
                template <typename Pattern>
                event fill(void* destination, const Pattern& pattern, std::size_t count,
                           const std::vector<event>& earlier)
                {
                    return write(List(earlier), destination, pattern, count);
                }

                friend bool operator==(const queue& left, const queue& right) noexcept
                {
                    return left.record_ == right.record_;
                }

                friend bool operator!=(const queue& left, const queue& right) noexcept
                {
                    return !(left == right);
                }

            private:
                friend struct SushiSYCL::Api::QueueAccess;
                friend struct std::hash<queue>;

                using List = SushiSYCL::Api::DependencyList;

                /// @brief Holds what the copies of a queue share.
                struct Record
                {
                        context owner;                    /**< Holds the device. */
                        device target;                    /**< Runs the commands. */
                        property_list properties;         /**< Holds the properties. */
                        SushiSYCL::Api::QueueShare share; /**< Holds the library's queue. */
                };

                /// @brief Lets the command of @p group use @p data, if that is an accessor.
                template <typename Data>
                static void require_accessor(handler& group, const Data& data)
                {
                    if constexpr (SushiSYCL::Api::is_accessor_v<Data>)
                    {
                        group.require(data);
                    }
                }

                /// @brief Runs @p kernel over @p shape, behind @p earlier.
                template <typename KernelName, typename Shape, typename Kernel>
                event run(const List& earlier, const Shape& shape, const Kernel& kernel)
                {
                    SushiSYCL::Api::QueueCommands commands(record_->share, earlier.view());
                    commands.template run_kernel<KernelName>(shape, kernel);
                    return commands.finish();
                }

                /// @brief Runs a kernel over @p extent that finishes reductions, behind @p earlier.
                template <typename KernelName, typename Extent, typename... Rest>
                event reduce(const List& earlier, const Extent& extent, const Rest&... rest)
                {
                    SushiSYCL::Api::QueueCommands commands(record_->share, earlier.view());
                    SushiSYCL::Api::with_kernel_and_terms(
                        [&commands, &extent](const auto& kernel, const auto& terms)
                        {
                            SushiSYCL::Api::launch_reductions<KernelName>(commands, extent, kernel,
                                                                          terms);
                        },
                        rest...);
                    return commands.finish();
                }

                /// @brief Holds the commands that follow behind @p earlier and what @p kind says.
                event block(const List& earlier, SushiSYCL::Api::BarrierKind kind)
                {
                    SushiSYCL::Api::QueueCommands commands(record_->share, earlier.view());
                    commands.block(kind);
                    return commands.finish();
                }

                /// @brief Gives a command without work, behind @p earlier.
                event end_behind(const List& earlier)
                {
                    return SushiSYCL::Api::QueueCommands(record_->share, earlier.view()).finish();
                }

                /// @brief Copies @p size bytes, behind @p earlier.
                event copy_bytes(const List& earlier, void* destination, const void* source,
                                 std::size_t size)
                {
                    SushiSYCL::Api::QueueCommands commands(record_->share, earlier.view());
                    commands.copy(destination, source, size);
                    return commands.finish();
                }

                /// @brief Writes @p pattern over and over, behind @p earlier.
                template <typename Pattern>
                event write(const List& earlier, void* destination, const Pattern& pattern,
                            std::size_t count)
                {
                    SushiSYCL::Api::QueueCommands commands(record_->share, earlier.view());
                    commands.fill(static_cast<Pattern*>(destination), pattern, count);
                    return commands.finish();
                }

                std::shared_ptr<const Record> record_;
        };

        namespace info
        {
            namespace queue
            {
                /// @brief Asks for the context of the queue.
                struct context : SushiSYCL::Api::QueueQuestion
                {
                        using return_type = sycl::context;

                        /// @brief Returns the answer of @p asked.
                        static return_type read(const sycl::queue& asked)
                        {
                            return asked.get_context();
                        }
                };

                /// @brief Asks for the device of the queue.
                struct device : SushiSYCL::Api::QueueQuestion
                {
                        using return_type = sycl::device;

                        /// @brief Returns the answer of @p asked.
                        static return_type read(const sycl::queue& asked)
                        {
                            return asked.get_device();
                        }
                };
            } // namespace queue
        } // namespace info
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Joins `sycl::queue` with the queues of the library.
    struct QueueAccess
    {
            /// @brief Returns the share @p queue has, valid while one of its copies lives.
            [[nodiscard]] static const QueueShare& share_of(const sycl::queue& queue) noexcept
            {
                return queue.record_->share;
            }
    };
} // namespace SushiSYCL::Api

/// @brief Hashes a queue; equal ones have equal hashes.
template <>
struct std::hash<sycl::queue>
{
        std::size_t operator()(const sycl::queue& queue) const noexcept
        {
            return std::hash<const void*>()(queue.record_.get());
        }
};
