/**************************************************************************/
/* forward_progress.hpp                                                   */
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
 * @file forward_progress.hpp
 * @brief Declares the version of the oneAPI extension for progress SushiSYCL has.
 * @author Mustafa Garip
 * @see modules/extension/forward_progress/README.md
 */

#pragma once

#include <SushiSYCL/forward_progress/execution_scope.hpp>
#include <SushiSYCL/forward_progress/forward_progress_guarantee.hpp>
#include <SushiSYCL/forward_progress/progress_descriptors.hpp>
#include <SushiSYCL/forward_progress/progress_properties.hpp>

/// @brief Is the version of `sycl_ext_oneapi_forward_progress` SushiSYCL has.
#define SYCL_EXT_ONEAPI_FORWARD_PROGRESS 1
