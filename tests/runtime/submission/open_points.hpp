/**************************************************************************/
/* open_points.hpp                                                        */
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
 * @file open_points.hpp
 * @brief Makes points the test reaches itself.
 * @author Mustafa Garip
 * @see tests/runtime/submission/README.md
 */

#pragma once

#include <utility>
#include <vector>

#include <SushiSYCL/submission/host_point.hpp>
#include <SushiSYCL/submission/mark.hpp>

/// @brief Returns a point that the test reaches, behind the marks of @p behind.
inline SushiSYCL::Runtime::HostPoint open_point(std::vector<SushiSYCL::Runtime::Mark> behind = {})
{
    return SushiSYCL::Runtime::HostPoint::create(std::move(behind)).value();
}
