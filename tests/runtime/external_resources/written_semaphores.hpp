/**************************************************************************/
/* written_semaphores.hpp                                                 */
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
 * @file written_semaphores.hpp
 * @brief Provides semaphores that write their uses down.
 * @author Mustafa Garip
 * @see tests/runtime/external_resources/README.md
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/external_resources/external_semaphore.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

/// @brief Writes down which semaphore a stream uses, and with which value.
class WrittenSemaphores final : public SushiSYCL::Runtime::ExternalSemaphoreCapability
{
    public:
        SushiSYCL::Result<SushiSYCL::Runtime::ImportedSemaphore>
        import_semaphore(const SushiSYCL::Runtime::ExternalSemaphoreRequest&) override
        {
            return SushiSYCL::Status::Unsupported;
        }

        SushiSYCL::Status release(SushiSYCL::Runtime::ImportedSemaphore) override
        {
            return SushiSYCL::Status::Ok;
        }

        SushiSYCL::Status wait(SushiSYCL::Runtime::Stream& stream,
                               SushiSYCL::Runtime::ImportedSemaphore semaphore,
                               std::uint64_t value) override
        {
            return write("wait", stream, semaphore, value);
        }

        SushiSYCL::Status signal(SushiSYCL::Runtime::Stream& stream,
                                 SushiSYCL::Runtime::ImportedSemaphore semaphore,
                                 std::uint64_t value) override
        {
            return write("signal", stream, semaphore, value);
        }

        std::vector<std::string> uses;                      /**< Lists the uses in order. */
        const SushiSYCL::Runtime::Stream* stream = nullptr; /**< Is the stream of the last one. */

    private:
        /// @brief Adds a use called @p name.
        SushiSYCL::Status write(const std::string& name, const SushiSYCL::Runtime::Stream& user,
                                SushiSYCL::Runtime::ImportedSemaphore semaphore,
                                std::uint64_t value)
        {
            stream = &user;
            uses.push_back(name + " " + std::to_string(static_cast<std::uintptr_t>(semaphore)) +
                           " " + std::to_string(value));
            return SushiSYCL::Status::Ok;
        }
};
