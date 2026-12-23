/**************************************************************************/
/* compile_access_kind.cpp                                                */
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
 * @file compile_access_kind.cpp
 * @brief Checks at compile time what an accessor asks of a buffer.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#include <SushiSYCL/buffers/access_kind.hpp>

using SushiSYCL::Api::access_kind;
using sycl::access_mode;
using sycl::target;

static_assert(!access_kind<access_mode::read, target::device>(false).writes);
static_assert(access_kind<access_mode::read, target::device>(false).needs_data);
static_assert(access_kind<access_mode::write, target::device>(false).needs_data);
static_assert(access_kind<access_mode::write, target::device>(false).writes);
static_assert(!access_kind<access_mode::read_write, target::device>(true).needs_data);
static_assert(!access_kind<access_mode::read, target::device>(false).is_on_host);
static_assert(access_kind<access_mode::read, target::host_task>(false).is_on_host);
