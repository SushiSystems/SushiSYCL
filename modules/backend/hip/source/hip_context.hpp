/**************************************************************************/
/* hip_context.hpp                                                        */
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
 * @file hip_context.hpp
 * @brief Declares HipContext, a device as HIP makes it current.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#pragma once

#include <SushiSYCL/hip/driver_api.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::HipBackend
{
    /// @brief Makes a device current on the calling thread; HIP keeps no context to give back.
    class HipContext final
    {
        public:
            /// @brief Names the device @p device of @p api, which outlives the object.
            HipContext(const HipApi& api, int device) noexcept;

            HipContext(const HipContext&) = delete;
            HipContext& operator=(const HipContext&) = delete;
            HipContext(HipContext&&) = delete;
            HipContext& operator=(HipContext&&) = delete;
            ~HipContext() = default;

            /// @brief Returns the device that is current on this thread, or -1.
            [[nodiscard]] static int current(const HipApi& api) noexcept;

            /// @brief Makes @p previous, an answer of current(), current again.
            static void restore(const HipApi& api, int previous) noexcept;

            /// @brief Checks that HIP takes the device.
            Status open();

            /// @brief Makes the device current on this thread.
            Status enter() const;

            /// @brief Returns HIP's number of the device.
            [[nodiscard]] int handle() const noexcept;

        private:
            const HipApi& api_;
            int device_;
    };
} // namespace SushiSYCL::HipBackend
