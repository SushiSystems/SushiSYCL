/**************************************************************************/
/* vulkan_handle.hpp                                                      */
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
 * @file vulkan_handle.hpp
 * @brief Asks Vulkan for the handle another interface imports an object by.
 * @author Mustafa Garip
 * @see docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md
 */

#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>

#include <SushiSYCL/dynamic_library/named_function.hpp>

#include "vulkan_declarations.hpp"
#include "vulkan_device.hpp"
#include "vulkan_functions.hpp"
#include "vulkan_platform.hpp"

namespace VulkanInterop
{
    /// @brief Names the function that gives handles to one kind of object.
    struct HandleFunction
    {
            const char* name;              /**< Is the function. */
            Vulkan::StructureType request; /**< Names the structure it takes. */
    };

    /// @brief Is that structure, which has the same fields for every kind of object.
    template <typename Object>
    struct HandleRequest
    {
            Vulkan::StructureType type; /**< Names the structure. */
            const void* next;           /**< Points to no more. */
            Object object;              /**< Is the object. */
            std::uint32_t handle_kind;  /**< Is the kind the object was made with. */
    };

    /// @brief Returns a new handle of @p object of @p device, or throws.
    /// @tparam Handle Is the type of a handle on this operating system.
    template <typename Handle, typename Object>
    [[nodiscard]] Handle handle_of(const VulkanDevice& device, Object object,
                                   const HandleFunction& function)
    {
        using Signature =
            Vulkan::Result(Vulkan::Device, const HandleRequest<Object>*, Handle*);
        using Pointer = typename SushiSYCL::NamedFunction<Signature>::Pointer;
        const SushiSYCL::NamedFunction<Signature> get_handle(
            reinterpret_cast<Pointer>(device.instance().function(function.name)), function.name);
        if (!get_handle)
        {
            throw std::runtime_error(std::string("Vulkan has no function ") + function.name);
        }
        const HandleRequest<Object> request{function.request, nullptr, object,
                                            vulkan_platform().handle_kind};
        Handle handle{};
        call(get_handle, device.handle(), &request, &handle);
        return handle;
    }
} // namespace VulkanInterop
