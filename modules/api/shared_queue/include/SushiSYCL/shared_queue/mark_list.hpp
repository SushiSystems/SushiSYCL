/**************************************************************************/
/* mark_list.hpp                                                          */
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
 * @file mark_list.hpp
 * @brief Lists points of the host a command starts behind.
 * @author Mustafa Garip
 * @see modules/api/shared_queue/README.md
 */

#pragma once

#include <vector>

#include <SushiSYCL/submission/mark.hpp>

namespace SushiSYCL::Api
{
    /// @brief Lists marks that name no command of a queue, for the dependencies of a command.
    struct MarkList
    {
            std::vector<Runtime::Mark> marks; /**< Holds the marks. */
    };
} // namespace SushiSYCL::Api
