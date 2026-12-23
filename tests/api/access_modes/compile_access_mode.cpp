/**************************************************************************/
/* compile_access_mode.cpp                                                */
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
 * @file compile_access_mode.cpp
 * @brief Checks at compile time what each mode does.
 * @author Mustafa Garip
 * @see tests/api/access_modes/README.md
 */

#include <SushiSYCL/access_modes/access_mode.hpp>

#include <type_traits>

using SushiSYCL::Api::is_reading_mode_v;
using SushiSYCL::Api::is_writing_mode_v;
using sycl::access_mode;

static_assert(is_reading_mode_v<access_mode::read> && !is_writing_mode_v<access_mode::read>);
static_assert(!is_reading_mode_v<access_mode::write> && is_writing_mode_v<access_mode::write>);
static_assert(is_reading_mode_v<access_mode::read_write> &&
              is_writing_mode_v<access_mode::read_write>);
static_assert(std::is_same_v<sycl::access::mode, access_mode>);
