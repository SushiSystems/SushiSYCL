/**************************************************************************/
/* vulkan_instance.cpp                                                    */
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
 * @file vulkan_instance.cpp
 * @brief Loads Vulkan and finds a GPU by its UUID.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#include "vulkan_instance.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

#include <SushiSYCL/dynamic_library/function_finder.hpp>
#include <SushiSYCL/dynamic_library/named_function.hpp>

#include "vulkan_platform.hpp"

namespace VulkanInterop
{
    OpenedVulkan VulkanInstance::open()
    {
        SushiSYCL::OpenedLibrary opened =
            SushiSYCL::DynamicLibrary::open(vulkan_platform().library);
        if (!opened.library)
        {
            return {nullptr, opened.problem};
        }
        const auto look_up =
            reinterpret_cast<LookUp>(opened.library->symbol("vkGetInstanceProcAddr"));
        if (look_up == nullptr)
        {
            return {nullptr, "the Vulkan loader exports no vkGetInstanceProcAddr"};
        }
        using CreateInstance = Vulkan::Result (*)(const Vulkan::InstanceRequest*, const void*,
                                                  Vulkan::Instance*);
        const auto create =
            reinterpret_cast<CreateInstance>(look_up(nullptr, "vkCreateInstance"));
        const Vulkan::Application application;
        Vulkan::InstanceRequest request;
        request.application = &application;
        Vulkan::Instance instance = nullptr;
        if (create == nullptr ||
            create(&request, nullptr, &instance) != Vulkan::Result::Success)
        {
            return {nullptr, "Vulkan 1.2 gives no instance"};
        }
        VulkanFunctions functions;
        SushiSYCL::FunctionFinder finder(
            [look_up, instance](const char* name)
            {
                return look_up(instance, name);
            });
        const char* const missing = functions.find(finder);
        if (missing != nullptr)
        {
            if (functions.destroy_instance)
            {
                functions.destroy_instance(instance, nullptr);
            }
            return {nullptr, std::string("Vulkan has no function ") + missing};
        }
        return {std::make_shared<const VulkanInstance>(std::move(*opened.library), look_up,
                                                       instance, functions),
                {}};
    }

    VulkanInstance::VulkanInstance(SushiSYCL::DynamicLibrary library, LookUp look_up,
                                   Vulkan::Instance instance, const VulkanFunctions& functions)
        : library_(std::move(library)), look_up_(look_up), instance_(instance),
          functions_(functions)
    {
    }

    VulkanInstance::~VulkanInstance()
    {
        functions_.destroy_instance(instance_, nullptr);
    }

    Vulkan::PhysicalDevice VulkanInstance::find_gpu(const Uuid& uuid) const
    {
        std::uint32_t count = 0;
        call(functions_.enumerate_physical_devices, instance_, &count, nullptr);
        std::vector<Vulkan::PhysicalDevice> gpus(count);
        call(functions_.enumerate_physical_devices, instance_, &count, gpus.data());
        const auto found = std::ranges::find_if(
            gpus,
            [&](Vulkan::PhysicalDevice gpu)
            {
                Vulkan::DeviceIdentity identity;
                Vulkan::DeviceProperties properties;
                properties.next = &identity;
                functions_.get_properties(gpu, &properties);
                return std::ranges::equal(identity.device_uuid, uuid);
            });
        return found == gpus.end() ? nullptr : *found;
    }
} // namespace VulkanInterop
