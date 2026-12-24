/**************************************************************************/
/* matrix.hpp                                                             */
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
 * @file matrix.hpp
 * @brief Includes the matrices of a sub-group, at the path of the oneAPI extension.
 * @author Mustafa Garip
 * @see modules/umbrella/spec_headers/README.md
 */

#pragma once

#include <SushiSYCL/matrix/joint_matrix.hpp>
#include <SushiSYCL/matrix/joint_matrix_load_checked.hpp>
#include <SushiSYCL/matrix/joint_matrix_operations.hpp>
#include <SushiSYCL/matrix/joint_matrix_prefetch.hpp>
#include <SushiSYCL/matrix/layout.hpp>
#include <SushiSYCL/matrix/matrix_combinations.hpp>
#include <SushiSYCL/matrix/matrix_type.hpp>
#include <SushiSYCL/matrix/prefetch_hints.hpp>
#include <SushiSYCL/matrix/use.hpp>
