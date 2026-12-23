/**************************************************************************/
/* mark_record.hpp                                                        */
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
 * @file mark_record.hpp
 * @brief Declares what the copies of a mark share.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <memory>

#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/submission/failure_cell.hpp>

namespace SushiSYCL::Runtime
{
    class InOrderQueue;

    /// @brief Holds a marker and the point it marks; the pool that made it uses it again.
    struct MarkRecord
    {
            std::unique_ptr<Marker> marker;        /**< Marks the point in the stream. */
            std::uint64_t sequence = 0;            /**< Numbers the last command before it. */
            std::shared_ptr<FailureCell> run;      /**< Holds the failure of its run. */
            std::shared_ptr<InOrderQueue> queue;   /**< Points to its queue while it is held. */
            std::atomic<std::uint32_t> holders{0}; /**< Counts the marks that name it. */
            MarkRecord* next = nullptr;            /**< Points to the next free record. */
    };
} // namespace SushiSYCL::Runtime
