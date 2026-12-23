/**************************************************************************/
/* compile_library_boundary_log_category.cpp                              */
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
 * @file compile_library_boundary_log_category.cpp
 * @brief Checks at compile time that the category carries the module's name.
 * @author Mustafa Garip
 * @see tests/api/library_boundary/README.md
 */

#include <SushiSYCL/library_boundary/library_boundary_log_category.hpp>

#include <string_view>

static_assert(std::string_view(SushiSYCL::Api::K_LIBRARY_BOUNDARY_LOG_CATEGORY.module()) ==
              "library_boundary");
