/**************************************************************************/
/* vendor.hpp                                                             */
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
 * @file vendor.hpp
 * @brief Declares what a vendor of the interface tells about its own part of it.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <concepts>
#include <cstdint>
#include <string_view>

namespace SushiSYCL::CudaInterface
{
    /**
     * @brief Is met by a type that holds what differs between CUDA and HIP.
     *
     * `Api` derives from `DriverFunctions`. `Attribute` numbers the properties of a device that
     * `read_traits` and `shared_parts` ask for. `Context` is made from an `Api` and the number of a
     * device and is what a call is made in: `CudaContext` and `HipContext` show its members.
     */
    template <typename Type>
    concept Vendor = requires {
        typename Type::Api;
        typename Type::Attribute;
        typename Type::Context;
        { Type::K_NAME } -> std::convertible_to<std::string_view>;
        { Type::K_LAUNCH_END } -> std::convertible_to<std::uintptr_t>;
        { Type::K_PEER_ATOMICS } -> std::convertible_to<int>;
    };
} // namespace SushiSYCL::CudaInterface
