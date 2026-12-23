/**************************************************************************/
/* usm_access.cpp                                                         */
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
 * @file usm_access.cpp
 * @brief Allocates, frees and looks up USM in the heap of a device.
 * @author Mustafa Garip
 */

#include <SushiSYCL/usm_allocation/usm_access.hpp>

#include <optional>

#include <SushiSYCL/backend_interface/memory.hpp>
#include <SushiSYCL/library_boundary/at_boundary.hpp>
#include <SushiSYCL/runtime_root/runtime_device.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/usm/usm_heap.hpp>

namespace SushiSYCL::Api
{
    namespace
    {
        /// @brief Returns the runtime's name of @p kind.
        Runtime::MemoryKind memory_kind_of(AllocationKind kind) noexcept
        {
            switch (kind)
            {
                case AllocationKind::Device: return Runtime::MemoryKind::Device;
                case AllocationKind::Host: return Runtime::MemoryKind::Host;
                case AllocationKind::Shared: break;
            }
            return Runtime::MemoryKind::Shared;
        }

        /// @brief Returns the program's name of @p kind.
        AllocationKind allocation_kind_of(Runtime::MemoryKind kind) noexcept
        {
            switch (kind)
            {
                case Runtime::MemoryKind::Device: return AllocationKind::Device;
                case Runtime::MemoryKind::Host: return AllocationKind::Host;
                case Runtime::MemoryKind::Shared: break;
            }
            return AllocationKind::Shared;
        }

        /// @brief Calls @p use with the memory of @p device, unless it cannot be opened.
        template <typename Use>
        Status with_memory_of(DeviceHandle device, const char* action, const Use& use) noexcept
        {
            return at_boundary(action,
                               [&]
                               {
                                   const Result<Runtime::UsmHeap*> heap = device->memory();
                                   return heap ? use(*heap.value()) : heap.status();
                               });
        }
    } // namespace

    Status allocate_usm(DeviceHandle device, AllocationKind kind, std::size_t size,
                        std::size_t alignment, void*& pointer) noexcept
    {
        return with_memory_of(device, "an allocation",
                              [&](Runtime::UsmHeap& heap)
                              {
                                  const Result<void*> made =
                                      heap.allocate(memory_kind_of(kind), size, alignment);
                                  pointer = made ? made.value() : nullptr;
                                  return made.status();
                              });
    }

    Status free_usm(DeviceHandle device, void* pointer) noexcept
    {
        return with_memory_of(device, "a free",
                              [&](Runtime::UsmHeap& heap)
                              {
                                  return heap.release(pointer);
                              });
    }

    Status find_usm(DeviceHandle device, const void* pointer, bool& is_found,
                    AllocationKind& kind) noexcept
    {
        return with_memory_of(device, "a query of a pointer",
                              [&](Runtime::UsmHeap& heap)
                              {
                                  const std::optional<Runtime::PointerInfo> found =
                                      heap.describe(pointer);
                                  is_found = found.has_value();
                                  if (found)
                                  {
                                      kind = allocation_kind_of(found->kind);
                                  }
                                  return Status::Ok;
                              });
    }
} // namespace SushiSYCL::Api
