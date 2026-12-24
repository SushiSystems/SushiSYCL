/**************************************************************************/
/* semaphore_commands.hpp                                                 */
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
 * @file semaphore_commands.hpp
 * @brief Declares the commands of a queue that use a semaphore of another interface.
 * @author Mustafa Garip
 * @see modules/runtime/external_resources/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/external_resources/external_semaphore.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Waits for a semaphore, also after a failure: a binary one would stay signalled.
    struct SemaphoreWaitCommand
    {
            static constexpr bool K_RUNS_AFTER_FAILURE = true;

            ExternalSemaphoreCapability& semaphores; /**< Knows the semaphore. */
            ImportedSemaphore semaphore;             /**< Is waited for. */
            std::uint64_t value;                     /**< Is the value that ends the wait. */

            /// @brief Gives the wait to @p stream.
            Status run(Stream& stream) const
            {
                return semaphores.wait(stream, semaphore, value);
            }

            /// @brief Returns the command, which owns nothing.
            [[nodiscard]] SemaphoreWaitCommand held() const noexcept
            {
                return *this;
            }
    };

    /// @brief Signals a semaphore, also after a failure: the other interface waits for it.
    struct SemaphoreSignalCommand
    {
            static constexpr bool K_RUNS_AFTER_FAILURE = true;

            ExternalSemaphoreCapability& semaphores; /**< Knows the semaphore. */
            ImportedSemaphore semaphore;             /**< Is signalled. */
            std::uint64_t value;                     /**< Is its new value. */

            /// @brief Gives the signal to @p stream.
            Status run(Stream& stream) const
            {
                return semaphores.signal(stream, semaphore, value);
            }

            /// @brief Returns the command, which owns nothing.
            [[nodiscard]] SemaphoreSignalCommand held() const noexcept
            {
                return *this;
            }
    };
} // namespace SushiSYCL::Runtime
