/**************************************************************************/
/* backend.hpp                                                            */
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
 * @file backend.hpp
 * @brief Declares a backend, the device interface one plugin drives.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/backend_interface/device.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Holds the devices one driver serves.
    struct Platform
    {
            std::string name;    /**< Names the platform. */
            std::string vendor;  /**< Names its maker. */
            std::string version; /**< Holds the version of its driver. */
            std::vector<std::unique_ptr<Device>>
                devices; /**< Lists its devices in a fixed order. */
    };

    /// @brief Finds the devices of one driver interface; it outlives them.
    class Backend
    {
        public:
            virtual ~Backend() = default;

            /// @brief Returns the name a device filter spells, in lower case.
            [[nodiscard]] virtual std::string_view name() const noexcept = 0;

            /// @brief Returns the number `sycl::backend` gives the backend.
            [[nodiscard]] virtual std::uint32_t number() const noexcept = 0;

            /**
             * @brief Finds the platforms of this machine and hands them over.
             *
             * A machine without the driver has none, which the backend logs in one INFO line.
             */
            [[nodiscard]] virtual std::vector<Platform> find_platforms() = 0;
    };
} // namespace SushiSYCL::Runtime
