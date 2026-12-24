/**************************************************************************/
/* recording_external_memory.hpp                                          */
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
 * @file recording_external_memory.hpp
 * @brief Declares an import of memory that only writes down what it is asked.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>
#include <string>

#include <SushiSYCL/external_resources/external_memory.hpp>

#include "driver_record.hpp"

/// @brief Maps memory into the bytes of a `DriverRecord`.
class RecordingExternalMemory final : public SushiSYCL::Runtime::ExternalMemoryCapability
{
        using Status = SushiSYCL::Status;
        using Memory = SushiSYCL::Runtime::ImportedMemory;

    public:
        /// @brief Writes to @p record.
        explicit RecordingExternalMemory(DriverRecord& record) : record_(record)
        {
        }

        SushiSYCL::Result<Memory>
        import_memory(const SushiSYCL::Runtime::ExternalMemoryRequest& request) override
        {
            return record_.create<Memory>("import_memory", " " + std::to_string(request.size));
        }

        SushiSYCL::Result<void*> map(Memory, const SushiSYCL::Runtime::MemoryPart& part) override
        {
            const Status status = record_.note("map", " " + std::to_string(part.offset) + "+" +
                                                          std::to_string(part.size));
            if (status != Status::Ok)
            {
                return status;
            }
            return static_cast<void*>(record_.memory.data() + part.offset);
        }

        Status unmap(void* address) override
        {
            const auto distance = static_cast<const std::byte*>(address) - record_.memory.data();
            return record_.note("unmap", " " + std::to_string(distance));
        }

        Status release(Memory memory) override
        {
            return record_.note("release_memory",
                                " " + std::to_string(static_cast<std::uintptr_t>(memory)));
        }

    private:
        DriverRecord& record_;
};
