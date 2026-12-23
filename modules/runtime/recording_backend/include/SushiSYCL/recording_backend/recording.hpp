/**************************************************************************/
/* recording.hpp                                                          */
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
 * @file recording.hpp
 * @brief Declares what a recorded context answers and what it has seen.
 * @author Mustafa Garip
 * @see modules/runtime/recording_backend/README.md
 */

#pragma once

#include <cstddef>
#include <deque>
#include <limits>
#include <string>
#include <vector>

#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::RecordingBackend
{
    /// @brief Holds the answers a test chooses for a context and what the context was asked.
    struct Recording
    {
            std::vector<std::string> calls; /**< Lists what the streams were given, in order. */
            std::deque<Status> answers;     /**< Answers the next commands; then `Ok`. */
            Status stream_creation = Status::Ok; /**< Answers a request for a stream. */
            Status marker_creation = Status::Ok; /**< Answers a request for a marker. */
            Status marker = Status::Ok;          /**< Answers a question to a marker. */
            std::deque<Status> kernels; /**< Answers the next requests for a kernel; then `Ok`. */
            Status end = Status::Ok;    /**< Answers `synchronise`. */
            bool is_reached = false;    /**< Says whether the markers are reached. */
            int markers = 0;            /**< Counts the markers created. */
            int questions = 0;          /**< Counts the calls of `Marker::is_reached`. */
            int waits = 0;              /**< Counts the calls of `Marker::wait`. */
            int synchronisations = 0;   /**< Counts the calls of `synchronise`. */
            /** Bounds the allocations alive at once; one more finds no memory. */
            std::size_t most_allocations = std::numeric_limits<std::size_t>::max();
    };
} // namespace SushiSYCL::RecordingBackend
