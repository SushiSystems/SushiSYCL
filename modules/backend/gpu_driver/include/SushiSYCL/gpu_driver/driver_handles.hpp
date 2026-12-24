/**************************************************************************/
/* driver_handles.hpp                                                     */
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
 * @file driver_handles.hpp
 * @brief Names what a GPU's driver creates, one type for each kind.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::GpuBackend
{
    /// @brief Names what a driver calls the context of a device, which is a number for some.
    enum class ContextHandle : std::uintptr_t
    {
    };

    /// @brief Names a stream of the driver.
    enum class StreamHandle : std::uintptr_t
    {
    };

    /// @brief Names an event of the driver.
    enum class EventHandle : std::uintptr_t
    {
    };

    /// @brief Names a loaded module of the driver.
    enum class ModuleHandle : std::uintptr_t
    {
    };

    /// @brief Names a kernel of a loaded module.
    enum class FunctionHandle : std::uintptr_t
    {
    };

    /// @brief Names a graph the driver takes nodes for.
    enum class GraphHandle : std::uintptr_t
    {
    };

    /// @brief Names a node of a graph of the driver.
    enum class NodeHandle : std::uintptr_t
    {
    };

    /// @brief Names a graph in the form the driver launches.
    enum class GraphLaunchHandle : std::uintptr_t
    {
    };

    /// @brief Returns the handle that names the object of the driver at @p object.
    template <typename Handle>
    [[nodiscard]] Handle handle_of(const void* object) noexcept
    {
        return static_cast<Handle>(reinterpret_cast<std::uintptr_t>(object));
    }

    /// @brief Returns the driver's own pointer to what @p handle names.
    template <typename Object, typename Handle>
    [[nodiscard]] Object object_of(Handle handle) noexcept
    {
        return reinterpret_cast<Object>(static_cast<std::uintptr_t>(handle));
    }
} // namespace SushiSYCL::GpuBackend
