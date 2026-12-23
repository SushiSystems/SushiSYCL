/**************************************************************************/
/* host_backend.hpp                                                       */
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
 * @file host_backend.hpp
 * @brief Declares the backend that runs kernels on the CPU.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

#include <SushiSYCL/backend_interface/backend.hpp>
#include <SushiSYCL/cpu_info/cpu_info.hpp>

namespace SushiSYCL::HostBackend
{
    /// @brief Serves the CPU as one device of one platform.
    class HostBackend final : public Runtime::Backend
    {
        public:
            /// @brief Holds the number `sycl::backend` gives this backend.
            static constexpr std::uint32_t K_NUMBER = 0x5359;

            /// @brief Serves the CPU @p cpu describes.
            explicit HostBackend(CpuInfo cpu);

            [[nodiscard]] std::string_view name() const noexcept override;
            [[nodiscard]] std::uint32_t number() const noexcept override;
            [[nodiscard]] std::vector<Runtime::Platform> find_platforms() override;

        private:
            CpuInfo cpu_;
    };
} // namespace SushiSYCL::HostBackend
