/**************************************************************************/
/* external_memory.hpp                                                    */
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
 * @file external_memory.hpp
 * @brief Declares how a context takes memory another interface of the GPU allocated.
 * @author Mustafa Garip
 * @see modules/runtime/external_resources/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include <SushiSYCL/external_resources/external_memory_kind.hpp>
#include <SushiSYCL/external_resources/external_resource.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Names memory a context has imported.
    enum class ImportedMemory : std::uintptr_t
    {
    };

    /// @brief Holds what is known about memory to be imported.
    struct ExternalMemoryRequest
    {
            ExternalMemoryKind kind;   /**< Says what the handle is. */
            ExternalResource resource; /**< Names the memory. */
            std::size_t size = 0;      /**< Counts the bytes of the whole allocation. */
    };

    /// @brief Holds a part of imported memory.
    struct MemoryPart
    {
            std::size_t offset = 0; /**< Counts the bytes before it. */
            std::size_t size = 0;   /**< Counts its bytes, at least one. */
    };

    /**
     * @brief Imports memory and gives it an address; any thread may call it.
     *
     * An NT handle stays the program's, which may close it after the import. A file descriptor is the
     * driver's after a successful import, and the program's after a failed one.
     */
    class ExternalMemoryCapability
    {
        public:
            static constexpr std::string_view K_CAPABILITY_NAME = "external_memory";

            virtual ~ExternalMemoryCapability() = default;

            /// @brief Imports the memory @p request names.
            /// @pre The device lists the kind in `K_EXTERNAL_MEMORY_KINDS`.
            [[nodiscard]] virtual Result<ImportedMemory>
            import_memory(const ExternalMemoryRequest& request) = 0;

            /// @brief Returns the address of @p part of @p memory, where the device reaches it as
            /// its own USM.
            /// @pre No other part of it is mapped.
            [[nodiscard]] virtual Result<void*> map(ImportedMemory memory,
                                                    const MemoryPart& part) = 0;

            /// @brief Ends the mapping at @p address.
            /// @pre No command given to a stream still uses it.
            virtual Status unmap(void* address) = 0;

            /// @brief Gives @p memory back.
            /// @pre No part of it is mapped.
            virtual Status release(ImportedMemory memory) = 0;
    };
} // namespace SushiSYCL::Runtime
