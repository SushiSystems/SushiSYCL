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

    GpuContext::GpuContext(GpuDriver driver) noexcept
        : driver_(std::move(driver)),
          memory_(*driver_.memory, allocations_),
          kernels_(*driver_.modules),
          clock_(*driver_.streams, *driver_.events)
    {
        if (driver_.ordered_memory != nullptr)
        {
            ordered_memory_.emplace(*driver_.ordered_memory, allocations_);
        }
        if (driver_.cooperation != nullptr)
        {
            cooperation_.emplace(*driver_.cooperation, *driver_.streams);
        }
        if (driver_.external_memory != nullptr)
        {
            external_memory_.emplace(*driver_.external_memory, allocations_);
        }
        if (driver_.external_semaphores != nullptr)
        {
            external_semaphores_.emplace(*driver_.external_semaphores);
        }
        if (driver_.peers != nullptr)
        {
            peers_.emplace(*driver_.peers);
        }
        if (driver_.graphs != nullptr)
        {
            graphs_.emplace(*driver_.graphs, *driver_.streams);
        }
    }

    Result<std::unique_ptr<Runtime::Stream>> GpuContext::create_stream()
    {
        const Result<StreamHandle> stream = driver_.streams->create_stream();
        if (!stream)
        {
            return stream.status();
        }
        try
        {
            return std::unique_ptr<Runtime::Stream>(
                std::make_unique<GpuStream>(*driver_.streams, stream.value()));
        }
        catch (const std::bad_alloc&)
        {
            driver_.streams->destroy_stream(stream.value());
            return Status::OutOfHostMemory;
        }
    }

    Result<std::unique_ptr<Runtime::Marker>> GpuContext::create_marker(Runtime::MarkerTiming timing)
    {
        const Result<EventHandle> event = driver_.events->create_event(timing);
        if (!event)
        {
            return event.status();
        }
        try
        {
            EventClock* const clock = timing == Runtime::MarkerTiming::Timed ? &clock_ : nullptr;
            return std::unique_ptr<Runtime::Marker>(
                std::make_unique<GpuMarker>(*driver_.events, event.value(), clock));
        }
        catch (const std::bad_alloc&)
        {
            driver_.events->destroy_event(event.value());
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
        if (name == Runtime::OrderedMemoryCapability::K_CAPABILITY_NAME)
        {
            return offered<Runtime::OrderedMemoryCapability>(ordered_memory_);
        }
        if (name == Runtime::CooperativeLaunchCapability::K_CAPABILITY_NAME)
        {
            return offered<Runtime::CooperativeLaunchCapability>(cooperation_);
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

    std::optional<PeerDevice> GpuContext::peer_device() const noexcept
    {
        return driver_.peers == nullptr ? std::nullopt : std::optional(driver_.peers->device());
    }
} // namespace SushiSYCL::GpuBackend
