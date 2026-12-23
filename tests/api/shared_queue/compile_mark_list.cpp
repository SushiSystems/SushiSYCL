/**************************************************************************/
/* compile_mark_list.cpp                                                  */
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
 * @file compile_mark_list.cpp
 * @brief Checks at compile time that a list of marks starts empty.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/mark_list.hpp>

#include <type_traits>

#include <SushiSYCL/event_tickets/event_reference.hpp>

using namespace SushiSYCL::Api;

static_assert(std::is_same_v<decltype(MarkList::marks), std::vector<SushiSYCL::Runtime::Mark>>);
static_assert(std::is_same_v<decltype(Dependencies::marks), const MarkList*>);
