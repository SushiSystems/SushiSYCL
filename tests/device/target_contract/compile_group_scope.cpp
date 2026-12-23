/**************************************************************************/
/* compile_group_scope.cpp                                                */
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
 * @file compile_group_scope.cpp
 * @brief Checks that the two groups are told apart and number a pair of entries.
 * @author Mustafa Garip
 * @see tests/device/target_contract/README.md
 */

#include <SushiSYCL/target_contract/group_scope.hpp>

using SushiSYCL::GroupScope;

static_assert(static_cast<int>(GroupScope::WorkGroup) == 0);
static_assert(static_cast<int>(GroupScope::SubGroup) == 1);
