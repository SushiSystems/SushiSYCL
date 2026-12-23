/**************************************************************************/
/* compile_backend.cpp                                                    */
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
 * @file compile_backend.cpp
 * @brief Checks at compile time that the host backend answers to its name here.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/backend.hpp>

#include <cstdint>

#include <SushiSYCL/host/host_backend.hpp>

static_assert(static_cast<std::uint32_t>(sycl::backend::ext_sushisycl_host) ==
              SushiSYCL::HostBackend::HostBackend::K_NUMBER);
