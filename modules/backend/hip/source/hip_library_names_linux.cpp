/**************************************************************************/
/* hip_library_names_linux.cpp                                            */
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
 * @file hip_library_names_linux.cpp
 * @brief Names the HIP runtime on Linux.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include "hip_library_names.hpp"

#if defined(__linux__)

namespace SushiSYCL::HipBackend
{
    const std::array<const char*, 2> K_HIP_LIBRARY_NAMES{"libamdhip64.so.7", "libamdhip64.so.6"};
} // namespace SushiSYCL::HipBackend

#endif
