/**************************************************************************/
/* cuda_context.hpp                                                       */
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
 * @file cuda_context.hpp
 * @brief Declares CudaContext, the primary context of a device.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <SushiSYCL/cuda/driver_api.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::CudaBackend
{
    /// @brief Holds the primary context of a device and gives it back at its end.
    class CudaContext final
    {
        public:
            /// @brief Names the context of the device @p device of @p api, which outlives the object.
            CudaContext(const CudaApi& api, int device) noexcept;

            CudaContext(const CudaContext&) = delete;
            CudaContext& operator=(const CudaContext&) = delete;
            CudaContext(CudaContext&&) = delete;
            CudaContext& operator=(CudaContext&&) = delete;
            ~CudaContext();

            /// @brief Returns the context that is current on this thread, or null.
            [[nodiscard]] static void* current(const CudaApi& api) noexcept;

            /// @brief Makes @p previous, an answer of current(), current again.
            static void restore(const CudaApi& api, void* previous) noexcept;

            /// @brief Takes the context from the driver.
            Status open();

            /// @brief Makes the context current on this thread.
            Status enter() const;

            /// @brief Returns the driver's name of the context.
            [[nodiscard]] void* handle() const noexcept;

        private:
            const CudaApi& api_;
            int device_;
            void* context_ = nullptr;
    };
} // namespace SushiSYCL::CudaBackend
