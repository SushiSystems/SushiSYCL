/**************************************************************************/
/* runtime_device.cpp                                                     */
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
 * @file runtime_device.cpp
 * @brief Defines the runtime's record of a device and the opening of its context.
 * @author Mustafa Garip
 * @see modules/runtime/runtime_root/README.md
 */

#include <SushiSYCL/runtime_root/runtime_device.hpp>

#include <utility>

#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/status/status_name.hpp>

#include "runtime_root_log_category.hpp"

namespace SushiSYCL::Runtime
{
    RuntimeDevice::RuntimeDevice(const Backend& backend, std::size_t platform, std::size_t position,
                                 DeviceKind kind, std::unique_ptr<Device> device) noexcept
        : backend_(&backend),
          platform_(platform),
          position_(position),
          kind_(kind),
          device_(std::move(device))
    {
    }

    const Backend& RuntimeDevice::backend() const noexcept
    {
        return *backend_;
    }

    std::size_t RuntimeDevice::platform() const noexcept
    {
        return platform_;
    }

    std::size_t RuntimeDevice::position() const noexcept
    {
        return position_;
    }

    DeviceKind RuntimeDevice::kind() const noexcept
    {
        return kind_;
    }

    const Device& RuntimeDevice::device() const noexcept
    {
        return *device_;
    }

    Result<Context*> RuntimeDevice::context()
    {
        const std::scoped_lock lock(context_mutex_);
        if (context_ == nullptr)
        {
            Result<std::unique_ptr<Context>> opened = device_->open_context();
            if (!opened)
            {
                SY_LOG_ERROR(K_RUNTIME_ROOT_LOG_CATEGORY,
                             "cannot open device {} of the backend {}: {}; the call fails and the "
                             "next one tries again",
                             position_, backend_->name(), status_name(opened.status()));
                return opened.status();
            }
            context_ = std::move(opened).value();
            memory_.emplace(*context_);
        }
        return context_.get();
    }

    Result<UsmHeap*> RuntimeDevice::memory()
    {
        const Result<Context*> opened = context();
        if (!opened)
        {
            return opened.status();
        }
        return &*memory_;
    }

    Result<std::unique_ptr<InOrderQueue>> RuntimeDevice::create_queue(MarkerTiming timing)
    {
        const Result<Context*> opened = context();
        if (!opened)
        {
            return opened.status();
        }
        return InOrderQueue::create(*opened.value(), backend_->number(), timing);
    }
} // namespace SushiSYCL::Runtime
