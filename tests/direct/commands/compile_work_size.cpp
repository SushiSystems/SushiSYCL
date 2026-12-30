/**************************************************************************/
/* compile_work_size.cpp                                                  */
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
 * @file compile_work_size.cpp
 * @brief Checks at compile time when a size holds no work-item.
 * @author Mustafa Garip
 * @see tests/direct/commands/README.md
 */

#include <SushiSYCL/commands/work_size.hpp>

using SushiSYCL::WorkSize;

static_assert(!WorkSize{}.is_empty());
static_assert(WorkSize{{0, 2, 3}}.is_empty());
static_assert(WorkSize{{2, 0, 3}}.is_empty());
static_assert(WorkSize{{2, 3, 0}}.is_empty());

static_assert(WorkSize{}.item_count() == 1);
static_assert(WorkSize{{2, 3, 4}}.item_count() == 24);
