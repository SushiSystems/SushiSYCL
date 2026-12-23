/**************************************************************************/
/* kernel_registry.cpp                                                    */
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
 * @file kernel_registry.cpp
 * @brief Finds the code of a kernel for a device.
 * @author Mustafa Garip
 */

#include <SushiSYCL/kernel_registry/kernel_registry.hpp>

#include <algorithm>
#include <new>
#include <utility>

#include <SushiSYCL/device_image/image_reader.hpp>
#include <SushiSYCL/kernel_registry/host_kernels.hpp>
#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/status/status_name.hpp>

#include "kernel_registry_log_category.hpp"

namespace SushiSYCL::Runtime
{
    /// @brief Holds the image of one source and the caches that may have loaded it.
    struct KernelRegistry::Unit
    {
            const void* binary;                /**< Names the binary the source is part of. */
            const std::byte* bytes;            /**< Points to the image. */
            DeviceImage::Image image;          /**< Views the image. */
            std::vector<ModuleCache*> modules; /**< Lists the caches asked for a kernel of it. */
    };

    namespace
    {
        /// @brief Returns whether a target of @p image has a kernel named @p name.
        bool holds(const DeviceImage::Image& image, std::string_view name)
        {
            return std::ranges::any_of(image.targets,
                                       [name](const DeviceImage::ImageTarget& target)
                                       {
                                           return std::ranges::binary_search(target.kernel_names,
                                                                             name);
                                       });
        }
    } // namespace

    KernelRegistry::KernelRegistry() = default;

    KernelRegistry::~KernelRegistry() = default;

    Status KernelRegistry::add(const void* binary, std::span<const std::byte> bytes)
    {
        try
        {
            DeviceImage::ImageReadResult read = DeviceImage::read_image(bytes);
            if (read.status != DeviceImage::ImageReadStatus::Ok)
            {
                SY_LOG_ERROR(K_KERNEL_REGISTRY_LOG_CATEGORY,
                             "a device image of {} bytes and format version {} cannot be read "
                             "(reason {}); its kernels run on no device",
                             bytes.size(), read.format_version, static_cast<int>(read.status));
                return Status::Unsupported;
            }
            auto unit = std::make_shared<Unit>(
                Unit{binary, bytes.data(), std::move(read.image), std::vector<ModuleCache*>()});
            const std::scoped_lock lock(mutex_);
            removed_.reserve(removed_.size() + units_.size() + 1);
            units_.push_back(std::move(unit));
            return Status::Ok;
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
    }

    void KernelRegistry::remove(const std::byte* bytes) noexcept
    {
        const std::scoped_lock lock(mutex_);
        const auto found = std::ranges::find(units_, bytes,
                                             [](const std::shared_ptr<Unit>& unit)
                                             {
                                                 return unit->bytes;
                                             });
        if (found == units_.end())
        {
            return;
        }
        removed_.push_back(std::move(*found));
        units_.erase(found);
    }

    Result<KernelHandle> KernelRegistry::look_up(KernelSlot& slot, std::size_t position,
                                                 Context& context)
    {
        try
        {
            unload_removed();
            Result<KernelHandle> handle = Status::Unsupported;
            if (const auto* const host_kernels = context.capability<HostKernelCapability>())
            {
                if (slot.host_kernel != nullptr)
                {
                    handle = host_kernels->handle_of(*slot.host_kernel);
                }
            }
            else
            {
                handle = find_in_images(slot, context.modules());
            }
            if (!handle)
            {
                SY_LOG_ERROR(K_KERNEL_REGISTRY_LOG_CATEGORY,
                             "the kernel {} has no code for device {}: {}; the launch is refused",
                             slot.name, position, status_name(handle.status()));
            }
            else if (position < KernelSlot::K_DEVICES)
            {
                std::atomic_ref<KernelHandle>(slot.handles[position])
                    .store(handle.value(), std::memory_order_release);
            }
            return handle;
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
    }

    Result<KernelHandle> KernelRegistry::find_in_images(const KernelSlot& slot,
                                                        ModuleCache& modules)
    {
        for (const std::shared_ptr<Unit>& unit : units_with(slot.binary, slot.name, modules))
        {
            Result<KernelHandle> handle = modules.find_kernel(unit->image, slot.name);
            if (handle.status() != Status::Unsupported)
            {
                return handle;
            }
        }
        return Status::Unsupported;
    }

    std::vector<std::shared_ptr<KernelRegistry::Unit>>
    KernelRegistry::units_with(const void* binary, std::string_view name, ModuleCache& modules)
    {
        std::vector<std::shared_ptr<Unit>> found;
        const std::scoped_lock lock(mutex_);
        for (const std::shared_ptr<Unit>& unit : units_)
        {
            if (unit->binary != binary || !holds(unit->image, name))
            {
                continue;
            }
            found.push_back(unit);
            if (std::ranges::find(unit->modules, &modules) == unit->modules.end())
            {
                unit->modules.push_back(&modules);
            }
        }
        return found;
    }

    void KernelRegistry::unload_removed()
    {
        std::vector<std::shared_ptr<Unit>> removed;
        {
            const std::scoped_lock lock(mutex_);
            if (removed_.empty())
            {
                return;
            }
            removed.reserve(units_.size());
            removed.swap(removed_);
        }
        for (const std::shared_ptr<Unit>& unit : removed)
        {
            for (ModuleCache* const modules : unit->modules)
            {
                modules->release(unit->image);
            }
        }
    }
} // namespace SushiSYCL::Runtime
