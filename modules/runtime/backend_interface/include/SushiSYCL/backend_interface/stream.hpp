/**************************************************************************/
/* stream.hpp                                                             */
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
 * @file stream.hpp
 * @brief Declares one in-order lane of a backend's work.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/backend_interface/backend_object.hpp>
#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/backend_interface/strided_copy.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Holds the element a set writes over and over; its size is 1, 2 or 4 bytes.
    struct SetPattern
    {
            std::uint32_t bits = 0; /**< Holds the element in its lowest bytes. */
            std::uint32_t size = 1; /**< Counts the bytes of the element. */

            friend bool operator==(const SetPattern&, const SetPattern&) = default;
    };

    /**
     * @brief Runs commands one after the other, in the order they were given.
     *
     * Every command returns once the backend has it. A failure a command reports itself leaves the
     * stream as it was; one that shows later is reported by `synchronise`. After a failure that broke
     * the device, every call of every stream of the device returns it. One thread at a time gives
     * commands. The destructor waits for the commands already given.
     */
    class Stream : public BackendObject
    {
        public:
            /// @brief Launches a kernel; the kernel object is copied before the call returns.
            virtual Status launch(const KernelLaunch& launch) = 0;

            /// @brief Copies @p size bytes between two places that do not overlap.
            virtual Status copy(void* destination, const void* source, std::size_t size) = 0;

            /// @brief Copies rows between two places that do not overlap.
            virtual Status copy_strided(const StridedCopy& copy) = 0;

            /// @brief Writes @p pattern @p count times from @p destination on.
            /// @pre @p destination is aligned to the size of the pattern.
            virtual Status set(void* destination, SetPattern pattern, std::size_t count) = 0;

            /// @brief Holds the commands that follow until @p marker is reached.
            /// @return `Status::ForeignObject` for a marker another backend made.
            virtual Status wait_for(const Marker& marker) = 0;

            /// @brief Records @p marker after every command given so far.
            /// @pre @p marker belongs to this stream's context.
            /// @return `Status::ForeignObject` for a marker another backend made.
            virtual Status record(Marker& marker) = 0;

            /// @brief Blocks the calling thread until every command given so far has ended.
            virtual Status synchronise() = 0;
    };
} // namespace SushiSYCL::Runtime
