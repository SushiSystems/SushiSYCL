/**************************************************************************/
/* external_semaphore.hpp                                                 */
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
 * @file external_semaphore.hpp
 * @brief Declares how a stream takes turns with the commands of another GPU interface.
 * @author Mustafa Garip
 * @see modules/runtime/external_resources/README.md
 */

#pragma once

#include <cstdint>
#include <string_view>

#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/external_resources/external_resource.hpp>
#include <SushiSYCL/external_resources/external_semaphore_kind.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Names a semaphore a context has imported.
    enum class ImportedSemaphore : std::uintptr_t
    {
    };

    /// @brief Holds what is known about a semaphore to be imported.
    struct ExternalSemaphoreRequest
    {
            ExternalSemaphoreKind kind; /**< Says what the handle is. */
            ExternalResource resource;  /**< Names the semaphore. */
    };

    /**
     * @brief Imports semaphores and gives streams commands that use them; any thread may call it.
     *
     * The handle of a semaphore changes its owner as that of memory does.
     */
    class ExternalSemaphoreCapability
    {
        public:
            static constexpr std::string_view K_CAPABILITY_NAME = "external_semaphore";

            virtual ~ExternalSemaphoreCapability() = default;

            /// @brief Imports the semaphore @p request names.
            /// @pre The device lists the kind in `K_EXTERNAL_SEMAPHORE_KINDS`.
            [[nodiscard]] virtual Result<ImportedSemaphore>
            import_semaphore(const ExternalSemaphoreRequest& request) = 0;

            /// @brief Gives @p semaphore back.
            /// @pre No command given to a stream still uses it.
            virtual Status release(ImportedSemaphore semaphore) = 0;

            /// @brief Holds the commands that follow in @p stream until @p semaphore has reached
            /// @p value, or is signalled when it does not count, and then resets that one.
            virtual Status wait(Stream& stream, ImportedSemaphore semaphore,
                                std::uint64_t value) = 0;

            /// @brief Sets @p semaphore to @p value behind the commands of @p stream, or signals it
            /// when it does not count.
            virtual Status signal(Stream& stream, ImportedSemaphore semaphore,
                                  std::uint64_t value) = 0;
    };
} // namespace SushiSYCL::Runtime
