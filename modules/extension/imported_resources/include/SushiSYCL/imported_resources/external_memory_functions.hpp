/**************************************************************************/
/* external_memory_functions.hpp                                          */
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
 * @file external_memory_functions.hpp
 * @brief Declares the functions that use memory of another interface as USM.
 * @author Mustafa Garip
 * @see modules/extension/imported_resources/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiSYCL/devices/aspect.hpp>
#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/devices/device_question.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/imported_resources/external_mem.hpp>
#include <SushiSYCL/imported_resources/external_mem_descriptor.hpp>
#include <SushiSYCL/imported_resources/external_mem_handle_type.hpp>
#include <SushiSYCL/imported_resources/resource_access.hpp>
#include <SushiSYCL/imported_resources/resource_device.hpp>
#include <SushiSYCL/imported_resources/resource_request.hpp>
#include <SushiSYCL/queues/queue.hpp>

/// @brief Says that memory of another interface can be used as USM.
#define SUSHISYCL_EXT_EXTERNAL_MEMORY 1

namespace SushiSYCL::Api
{
    /// @brief Throws `errc::invalid` when @p size counts no byte of external memory.
    inline void require_bytes(std::size_t size)
    {
        if (size == 0)
        {
            throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                                  "external memory of no bytes cannot be used");
        }
    }
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Returns whether @p importer takes memory by a handle of @p type.
            [[nodiscard]] inline bool supports_importing_handle_type(external_mem_handle_type type,
                                                                     const device& importer)
            {
                if (!importer.has(aspect::ext_oneapi_external_memory_import))
                {
                    return false;
                }
                const std::vector<std::uint64_t> kinds = SushiSYCL::Api::read_numbers(
                    SushiSYCL::Api::DeviceAccess::handle_of(importer), "external_memory_kinds");
                for (const std::uint64_t kind : kinds)
                {
                    if (kind == static_cast<std::uint64_t>(type))
                    {
                        return true;
                    }
                }
                return false;
            }

            /**
             * @brief Imports the memory @p description names for @p importer.
             *
             * An NT handle may be closed after the call; a file descriptor belongs to the driver
             * once the call has succeeded.
             * @throws sycl::exception with `errc::feature_not_supported` for a handle type the
             *         device does not take.
             */
            template <typename ResourceType>
            [[nodiscard]] external_mem
            import_external_memory(external_mem_descriptor<ResourceType> description,
                                   const device& importer, const context& owner)
            {
                SushiSYCL::Api::require_bytes(description.size_in_bytes);
                external_mem memory;
                SushiSYCL::Api::require(
                    SushiSYCL::Api::import_memory(
                        SushiSYCL::Api::resource_device(importer, owner),
                        SushiSYCL::Api::request_of(description.external_resource,
                                                   description.handle_type),
                        description.size_in_bytes, memory.raw_handle),
                    "the import of memory");
                return memory;
            }

            /// @brief Imports memory for the device of @p importer.
            template <typename ResourceType>
            [[nodiscard]] external_mem
            import_external_memory(external_mem_descriptor<ResourceType> description,
                                   const queue& importer)
            {
                return import_external_memory(description, importer.get_device(),
                                              importer.get_context());
            }

            /// @brief Returns the address of @p size bytes behind the first @p offset of @p memory;
            /// it is device USM until `unmap_external_linear_memory`, and `sycl::free` refuses it.
            [[nodiscard]] inline void* map_external_linear_memory(external_mem memory,
                                                                  std::uint64_t offset,
                                                                  std::uint64_t size,
                                                                  const device& importer,
                                                                  const context& owner)
            {
                SushiSYCL::Api::require_bytes(static_cast<std::size_t>(size));
                void* address = nullptr;
                SushiSYCL::Api::require(
                    SushiSYCL::Api::map_memory(SushiSYCL::Api::resource_device(importer, owner),
                                               memory.raw_handle, static_cast<std::size_t>(offset),
                                               static_cast<std::size_t>(size), address),
                    "the mapping of external memory");
                return address;
            }

            /// @brief Maps memory for the device of @p importer.
            [[nodiscard]] inline void* map_external_linear_memory(external_mem memory,
                                                                  std::uint64_t offset,
                                                                  std::uint64_t size,
                                                                  const queue& importer)
            {
                return map_external_linear_memory(memory, offset, size, importer.get_device(),
                                                  importer.get_context());
            }

            /// @brief Ends the mapping at @p address, which no command uses any more.
            inline void unmap_external_linear_memory(void* address, const device& importer,
                                                     const context& owner)
            {
                SushiSYCL::Api::require(
                    SushiSYCL::Api::unmap_memory(SushiSYCL::Api::resource_device(importer, owner),
                                                 address),
                    "the end of a mapping of external memory");
            }

            /// @brief Ends a mapping for the device of @p importer.
            inline void unmap_external_linear_memory(void* address, const queue& importer)
            {
                unmap_external_linear_memory(address, importer.get_device(),
                                             importer.get_context());
            }

            /// @brief Gives @p memory back, of which no part is mapped any more.
            inline void release_external_memory(external_mem memory, const device& importer,
                                                const context& owner)
            {
                SushiSYCL::Api::require(
                    SushiSYCL::Api::release_memory(SushiSYCL::Api::resource_device(importer, owner),
                                                   memory.raw_handle),
                    "the release of external memory");
            }

            /// @brief Gives back memory of the device of @p importer.
            inline void release_external_memory(external_mem memory, const queue& importer)
            {
                release_external_memory(memory, importer.get_device(), importer.get_context());
            }
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
