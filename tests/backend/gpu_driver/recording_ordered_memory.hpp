/**************************************************************************/
/* recording_ordered_memory.hpp                                           */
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
 * @file recording_ordered_memory.hpp
 * @brief Declares a stream's allocations out of the bytes of a record.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/gpu_driver/ordered_memory_calls.hpp>

#include "driver_record.hpp"

/// @brief Allocates in every stream out of a `DriverRecord`.
class RecordingOrderedMemory final : public SushiSYCL::GpuBackend::OrderedMemoryCalls
{
        using StreamHandle = SushiSYCL::GpuBackend::StreamHandle;

    public:
        /// @brief Writes to @p record, which outlives the object.
        explicit RecordingOrderedMemory(DriverRecord& record) : record_(record)
        {
        }

        SushiSYCL::Result<void*> allocate(StreamHandle, std::size_t size) override
        {
            return record_.allocate("allocate_ordered", size);
        }

        SushiSYCL::Status release(StreamHandle, void* block) override
        {
            return record_.note("release_ordered", record_.place_of(block));
        }

    private:
        DriverRecord& record_;
};
