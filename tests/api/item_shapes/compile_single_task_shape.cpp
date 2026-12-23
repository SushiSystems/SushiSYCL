/**************************************************************************/
/* compile_single_task_shape.cpp                                          */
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
 * @file compile_single_task_shape.cpp
 * @brief Checks at compile time that a single task is one work-item without an argument.
 * @author Mustafa Garip
 * @see tests/api/item_shapes/README.md
 */

#include <SushiSYCL/item_shapes/single_task_shape.hpp>

#include <SushiSYCL/commands/is_launch_shape.hpp>

using SushiSYCL::is_launch_shape_v;
using SushiSYCL::Api::SingleTaskShape;

namespace
{
    /// @brief Takes nothing.
    struct Task
    {
            void operator()() const;
    };

    /// @brief Takes a number.
    struct NoTask
    {
            void operator()(int index) const;
    };
} // namespace

static_assert(SingleTaskShape{}.global_size().counts[2] == 1);
static_assert(SingleTaskShape{}.local_size().is_empty());
static_assert(is_launch_shape_v<SingleTaskShape, Task>);
static_assert(!is_launch_shape_v<SingleTaskShape, NoTask>);
