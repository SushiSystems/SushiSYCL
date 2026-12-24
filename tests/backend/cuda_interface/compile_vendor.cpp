/**************************************************************************/
/* compile_vendor.cpp                                                     */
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
 * @file compile_vendor.cpp
 * @brief Checks what is taken for a vendor.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/vendor.hpp>

#include "fake_vendor.hpp"

namespace
{
    /// @brief Names no function, no context and no attribute.
    struct Nameless
    {
    };
} // namespace

static_assert(SushiSYCL::CudaInterface::Vendor<FakeVendor>);
static_assert(!SushiSYCL::CudaInterface::Vendor<Nameless>);
