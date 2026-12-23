/**************************************************************************/
/* recorded_queue.hpp                                                     */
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
 * @file recorded_queue.hpp
 * @brief Holds what the queue tests need over a recorded context.
 * @author Mustafa Garip
 * @see tests/runtime/submission/README.md
 */

#pragma once

#include <cstdint>
#include <memory>

#include <SushiSYCL/recording_backend/recording_context.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

using SushiSYCL::RecordingBackend::RecordingContext;

/// @brief Returns an untimed queue of @p context, of the backend numbered @p backend.
inline std::unique_ptr<SushiSYCL::Runtime::InOrderQueue> queue_of(RecordingContext& context,
                                                                  std::uint32_t backend = 1)
{
    return SushiSYCL::Runtime::InOrderQueue::create(context, backend,
                                                    SushiSYCL::Runtime::MarkerTiming::Untimed)
        .value();
}

/// @brief Is a copy of 4 bytes between places nobody reads.
inline constexpr SushiSYCL::Runtime::CopyCommand K_SOME_COMMAND{nullptr, nullptr, 4};
