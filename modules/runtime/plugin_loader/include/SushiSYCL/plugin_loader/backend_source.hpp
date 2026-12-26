/**************************************************************************/
/* backend_source.hpp                                                     */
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
 * @file backend_source.hpp
 * @brief Declares where the runtime takes its backends from.
 * @author Mustafa Garip
 * @see modules/runtime/plugin_loader/README.md
 */

#pragma once

#include <memory>
#include <vector>

#include <SushiSYCL/backend_interface/backend.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Hands the runtime its backends.
    class BackendSource
    {
        public:
            virtual ~BackendSource() = default;

            /// @brief Returns every backend there is, in an order that is the same on each run.
            [[nodiscard]] virtual std::vector<std::unique_ptr<Backend>> load() = 0;
    };
} // namespace SushiSYCL::Runtime
