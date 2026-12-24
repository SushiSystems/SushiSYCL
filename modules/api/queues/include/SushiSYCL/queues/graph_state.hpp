/**************************************************************************/
/* graph_state.hpp                                                        */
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
 * @file graph_state.hpp
 * @brief Declares the types a queue names to launch a graph.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <cstdint>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Says what a program can do with a graph.
            enum class graph_state : std::uint32_t
            {
                modifiable, /**< It gets nodes. */
                executable, /**< It is launched. */
            };

            /// @brief Holds commands that a queue runs at once; the module `extension/oneapi_graph`
            /// defines it.
            template <graph_state State>
            class command_graph;
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
