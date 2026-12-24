/**************************************************************************/
/* compile_property_order.cpp                                             */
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
 * @file compile_property_order.cpp
 * @brief Checks the numbers of names against published hashes.
 * @author Mustafa Garip
 * @see tests/extension/property_lists/README.md
 */

#include <SushiSYCL/property_lists/property_order.hpp>

using SushiSYCL::Extension::property_order;

// The test values are those of the FNV reference code.
static_assert(property_order("") == 0xCBF29CE484222325);
static_assert(property_order("a") == 0xAF63DC4C8601EC8C);
static_assert(property_order("foobar") == 0x85944171F73967E8);
