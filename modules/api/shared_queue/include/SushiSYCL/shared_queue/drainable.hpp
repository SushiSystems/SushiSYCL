/**************************************************************************/
/* drainable.hpp                                                          */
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
 * @file drainable.hpp
 * @brief Declares Drainable, an object the device may still use when nobody holds it.
 * @author Mustafa Garip
 * @see modules/api/shared_queue/README.md
 */

#pragma once

#include <SushiSYCL/shared_queue/drain_state.hpp>

namespace SushiSYCL::Api
{
    /// @brief Knows how far the device is with it; its end waits until the device has done.
    class Drainable
    {
        public:
            virtual ~Drainable() = default;

            /// @brief Returns how far the device is with everything it got from the object.
            [[nodiscard]] virtual DrainState drain_state() = 0;
    };
} // namespace SushiSYCL::Api
