/**************************************************************************/
/* open_graph.cpp                                                         */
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
 * @file open_graph.cpp
 * @brief Implements OpenGraph.
 * @author Mustafa Garip
 * @see modules/api/graph_recording/README.md
 */

#include <SushiSYCL/graph_recording/open_graph.hpp>

#include <atomic>

namespace SushiSYCL::Api
{
    namespace
    {
        /// @brief Returns a number for a graph; numbers come round after 2 billion graphs.
        std::uint32_t next_number() noexcept
        {
            constexpr std::uint32_t K_NUMBER_BITS = 0x7fffffff;
            static std::atomic<std::uint32_t> given{0};
            return given.fetch_add(1, std::memory_order_relaxed) & K_NUMBER_BITS;
        }
    } // namespace

    OpenGraph::OpenGraph() noexcept : number_(next_number())
    {
    }

    std::uint32_t OpenGraph::number() const noexcept
    {
        return number_;
    }

    Runtime::Graph OpenGraph::copy() const
    {
        const std::scoped_lock lock(mutex_);
        return graph_;
    }
} // namespace SushiSYCL::Api
