/**************************************************************************/
/* core_queue.cpp                                                         */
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
 * @file core_queue.cpp
 * @brief Implements the core path over the runtime's own in-order queue.
 * @author Mustafa Garip
 * @see applications/benchmarks/launch/README.md
 */

#include "core_queue.hpp"

#include <atomic>
#include <utility>

#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>
#include <SushiSYCL/submission/mark.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

namespace LaunchBenchmark
{
    namespace
    {
        using SushiSYCL::Status;
        using SushiSYCL::Runtime::InOrderQueue;
        using SushiSYCL::Runtime::KernelHandle;

        /// @brief Owns the queue.
        class RuntimeQueue final : public CoreQueue
        {
            public:
                /// @brief Takes the queue of the device at @p position in the runtime's list.
                RuntimeQueue(std::unique_ptr<InOrderQueue> queue, std::size_t position)
                    : queue_(std::move(queue)), position_(position)
                {
                }

                Status launch(const SushiSYCL::LaunchRequest& request) override
                {
                    const std::atomic_ref<KernelHandle> known(request.kernel->handles[position_]);
                    SushiSYCL::Runtime::KernelLaunch launch;
                    launch.kernel = known.load(std::memory_order_acquire);
                    if (launch.kernel == nullptr)
                    {
                        return Status::Unsupported;
                    }
                    launch.argument = request.argument;
                    launch.argument_size = request.argument_size;
                    launch.argument_alignment = request.argument_alignment;
                    for (std::size_t dimension = 0; dimension < 3; ++dimension)
                    {
                        launch.global_range[dimension] = request.global_size.counts[dimension];
                        launch.local_range[dimension] = request.local_size.counts[dimension];
                    }
                    return queue_->issue(SushiSYCL::Runtime::LaunchCommand{launch});
                }

                Status set(void* destination, SushiSYCL::SetElement element,
                           std::size_t count) override
                {
                    return queue_->issue(SushiSYCL::Runtime::SetCommand{
                        destination, {element.bits, element.size}, count});
                }

                Status wait() override
                {
                    const SushiSYCL::Result<SushiSYCL::Runtime::Mark> end = queue_->mark();
                    return end ? end.value().wait() : end.status();
                }

            private:
                std::unique_ptr<InOrderQueue> queue_;
                std::size_t position_;
        };
    } // namespace

    std::unique_ptr<CoreQueue> CoreQueue::open(const sycl::queue& queue)
    {
        const SushiSYCL::Api::QueueDevice& device =
            SushiSYCL::Api::QueueAccess::share_of(queue).get()->device();
        SushiSYCL::Result<std::unique_ptr<InOrderQueue>> opened = InOrderQueue::create(
            *device.context, device.backend, SushiSYCL::Runtime::MarkerTiming::Untimed);
        if (!opened)
        {
            return nullptr;
        }
        return std::make_unique<RuntimeQueue>(std::move(opened.value()), device.position);
    }
} // namespace LaunchBenchmark
