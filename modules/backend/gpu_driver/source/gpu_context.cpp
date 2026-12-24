/**************************************************************************/
/* gpu_context.cpp                                                        */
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
 * @file gpu_context.cpp
 * @brief Creates the streams and the markers of a GPU.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include "gpu_context.hpp"

#include <new>
#include <utility>

#include "gpu_marker.hpp"
#include "gpu_stream.hpp"

namespace SushiSYCL::GpuBackend
{
    namespace
    {
        /// @brief Returns the object @p feature holds as its capability, or null without one.
        template <typename Capability, typename Feature>
        void* offered(std::optional<Feature>& feature) noexcept
        {
            return feature ? static_cast<Capability*>(&*feature) : nullptr;
        }
    } // namespace

    GpuContext::GpuContext(std::unique_ptr<GpuDriver> driver) noexcept
        : driver_(std::move(driver)),
          memory_(*driver_, allocations_),
          ordered_memory_(*driver_, allocations_),
          cooperation_(*driver_),
          kernels_(*driver_),
          clock_(*driver_)
    {
        if (Runtime::ExternalMemoryCapability* const memory = driver_->external_memory())
        {
            external_memory_.emplace(*memory, allocations_);
        }
        if (ExternalSemaphoreCalls* const semaphores = driver_->external_semaphores())
        {
            external_semaphores_.emplace(*semaphores);
        }
        if (PeerCalls* const peers = driver_->peers())
        {
            peers_.emplace(*peers);
        }
        if (GraphCalls* const graphs = driver_->graphs())
        {
            graphs_.emplace(*graphs, *driver_);
        }
    }

    Result<std::unique_ptr<Runtime::Stream>> GpuContext::create_stream()
    {
        const Result<StreamHandle> stream = driver_->create_stream();
        if (!stream)
        {
            return stream.status();
        }
        try
        {
            return std::unique_ptr<Runtime::Stream>(
                std::make_unique<GpuStream>(*driver_, stream.value()));
        }
        catch (const std::bad_alloc&)
        {
            driver_->destroy_stream(stream.value());
            return Status::OutOfHostMemory;
        }
    }

    Result<std::unique_ptr<Runtime::Marker>> GpuContext::create_marker(Runtime::MarkerTiming timing)
    {
        const Result<EventHandle> event = driver_->create_event(timing);
        if (!event)
        {
            return event.status();
        }
        try
        {
            EventClock* const clock = timing == Runtime::MarkerTiming::Timed ? &clock_ : nullptr;
            return std::unique_ptr<Runtime::Marker>(
                std::make_unique<GpuMarker>(*driver_, event.value(), clock));
        }
        catch (const std::bad_alloc&)
        {
            driver_->destroy_event(event.value());
            return Status::OutOfHostMemory;
        }
    }

    Runtime::Memory& GpuContext::memory() noexcept
    {
        return memory_;
    }

    Runtime::KernelLoader& GpuContext::kernels() noexcept
    {
        return kernels_;
    }

    void* GpuContext::find_capability(std::string_view name) noexcept
    {
        if (name == Runtime::OrderedMemoryCapability::K_CAPABILITY_NAME &&
            driver_->has_ordered_memory())
        {
            return static_cast<Runtime::OrderedMemoryCapability*>(&ordered_memory_);
        }
        if (name == Runtime::CooperativeLaunchCapability::K_CAPABILITY_NAME &&
            driver_->has_cooperative_launch())
        {
            return static_cast<Runtime::CooperativeLaunchCapability*>(&cooperation_);
        }
        if (name == Runtime::ExternalMemoryCapability::K_CAPABILITY_NAME)
        {
            return offered<Runtime::ExternalMemoryCapability>(external_memory_);
        }
        if (name == Runtime::ExternalSemaphoreCapability::K_CAPABILITY_NAME)
        {
            return offered<Runtime::ExternalSemaphoreCapability>(external_semaphores_);
        }
        if (name == Runtime::PeerAccessCapability::K_CAPABILITY_NAME)
        {
            return offered<Runtime::PeerAccessCapability>(peers_);
        }
        if (name == Runtime::GraphCapability::K_CAPABILITY_NAME)
        {
            return offered<Runtime::GraphCapability>(graphs_);
        }
        return nullptr;
    }

    PeerCalls* GpuContext::peer_calls() noexcept
    {
        return driver_->peers();
    }
} // namespace SushiSYCL::GpuBackend
