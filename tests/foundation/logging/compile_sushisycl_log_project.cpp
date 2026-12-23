/**************************************************************************/
/* compile_sushisycl_log_project.cpp                                      */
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
 * @file compile_sushisycl_log_project.cpp
 * @brief Checks at compile time the name and the level variable of the SushiSYCL log project.
 * @author Mustafa Garip
 * @see tests/foundation/logging/README.md
 */

#include <SushiSYCL/logging/sushisycl_log_project.hpp>

static_assert(SushiSYCL::K_SUSHISYCL_LOG_PROJECT.name() == "sushisycl");
static_assert(SushiSYCL::K_SUSHISYCL_LOG_PROJECT.level_variable() == "SY_LOG_LEVEL");
