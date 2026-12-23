/**************************************************************************/
/* stream_commands.hpp                                                    */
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
 * @file stream_commands.hpp
 * @brief Declares the commands every stream takes: a launch, copies and a set.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/backend_interface/strided_copy.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/held_launch.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Launches a kernel; the launch and its kernel object stay with the caller.
    struct LaunchCommand
    {
            static constexpr bool K_RUNS_AFTER_FAILURE = false;

            const KernelLaunch& launch; /**< Holds the launch. */

            /// @brief Gives the launch to @p stream.
            Status run(Stream& stream) const
            {
                return stream.launch(launch);
            }

            /// @brief Returns the launch with a copy of its kernel object.
            [[nodiscard]] HeldLaunch held() const
            {
                return HeldLaunch(launch);
            }
    };

    /// @brief Copies bytes between two places that do not overlap.
    struct CopyCommand
    {
            static constexpr bool K_RUNS_AFTER_FAILURE = false;

            void* destination;  /**< Points to the first byte written. */
            const void* source; /**< Points to the first byte read. */
            std::size_t size;   /**< Counts the bytes. */

            /// @brief Gives the copy to @p stream.
            Status run(Stream& stream) const
            {
                return stream.copy(destination, source, size);
            }

            /// @brief Returns the copy itself.
            [[nodiscard]] CopyCommand held() const noexcept
            {
                return *this;
            }
    };

    /// @brief Copies rows, as a command that keeps their description.
    struct HeldStridedCopy
    {
            static constexpr bool K_RUNS_AFTER_FAILURE = false;

            StridedCopy copy; /**< Holds the copy. */

            /// @brief Gives the copy to @p stream.
            Status run(Stream& stream) const
            {
                return stream.copy_strided(copy);
            }
    };

    /// @brief Copies rows between two places that do not overlap.
    struct StridedCopyCommand
    {
            static constexpr bool K_RUNS_AFTER_FAILURE = false;

            const StridedCopy& copy; /**< Holds the copy. */

            /// @brief Gives the copy to @p stream.
            Status run(Stream& stream) const
            {
                return stream.copy_strided(copy);
            }

            /// @brief Returns the copy with its description.
            [[nodiscard]] HeldStridedCopy held() const noexcept
            {
                return {copy};
            }
    };

    /// @brief Writes one element over and over.
    struct SetCommand
    {
            static constexpr bool K_RUNS_AFTER_FAILURE = false;

            void* destination;  /**< Points to the first element, aligned to its size. */
            SetPattern pattern; /**< Holds the element. */
            std::size_t count;  /**< Counts the elements. */

            /// @brief Gives the set to @p stream.
            Status run(Stream& stream) const
            {
                return stream.set(destination, pattern, count);
            }

            /// @brief Returns the set itself.
            [[nodiscard]] SetCommand held() const noexcept
            {
                return *this;
            }
    };
} // namespace SushiSYCL::Runtime
