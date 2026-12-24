/**************************************************************************/
/* met_needs.hpp                                                          */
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
 * @file met_needs.hpp
 * @brief Declares meets_needs, which asks a device whether it can run a kernel.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL
{
    struct DeviceNeeds;

    namespace Runtime
    {
        class Device;
    } // namespace Runtime
} // namespace SushiSYCL

namespace SushiSYCL::Api
{
    /// @brief Returns `Status::Ok` for a @p device with all that @p needs names.
    /// @return `Status::WeakerProgress` when it lacks a promise about progress alone, and
    ///         `Status::Unsupported` when it lacks anything else.
    Status check_needs(const Runtime::Device& device, const DeviceNeeds& needs);
} // namespace SushiSYCL::Api
