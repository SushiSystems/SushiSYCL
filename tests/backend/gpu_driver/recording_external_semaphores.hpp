/**************************************************************************/
/* recording_external_semaphores.hpp                                      */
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
 * @file recording_external_semaphores.hpp
 * @brief Declares semaphores of another interface that only write down how they are used.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#pragma once

#include <cstdint>
#include <string>

#include <SushiSYCL/gpu_driver/external_semaphore_calls.hpp>

#include "driver_record.hpp"

/// @brief Writes every wait and signal to a `DriverRecord`.
class RecordingExternalSemaphores final : public SushiSYCL::GpuBackend::ExternalSemaphoreCalls
{
        using Status = SushiSYCL::Status;
        using StreamHandle = SushiSYCL::GpuBackend::StreamHandle;
        using Semaphore = SushiSYCL::Runtime::ImportedSemaphore;

    public:
        /// @brief Writes to @p record.
        explicit RecordingExternalSemaphores(DriverRecord& record) : record_(record)
        {
        }

        SushiSYCL::Result<Semaphore>
        import_semaphore(const SushiSYCL::Runtime::ExternalSemaphoreRequest&) override
        {
            return record_.create<Semaphore>("import_semaphore");
        }

        Status release(Semaphore semaphore) override
        {
            return record_.note("release_semaphore", number_of(semaphore));
        }

        Status wait(StreamHandle stream, Semaphore semaphore, std::uint64_t value) override
        {
            return record_.note("wait_semaphore", uses(stream, semaphore, value));
        }

        Status signal(StreamHandle stream, Semaphore semaphore, std::uint64_t value) override
        {
            return record_.note("signal_semaphore", uses(stream, semaphore, value));
        }

    private:
        /// @brief Returns the number behind @p handle.
        template <typename Handle>
        static std::string number_of(Handle handle)
        {
            return " " + std::to_string(static_cast<std::uintptr_t>(handle));
        }

        /// @brief Returns the numbers of a use in the order of its parameters.
        static std::string uses(StreamHandle stream, Semaphore semaphore, std::uint64_t value)
        {
            return number_of(stream) + number_of(semaphore) + " " + std::to_string(value);
        }

        DriverRecord& record_;
};
