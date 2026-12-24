/**************************************************************************/
/* compile_forward_progress_guarantee.cpp                                 */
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
 * @file compile_forward_progress_guarantee.cpp
 * @brief Checks that the promises have the numbers of the specification.
 * @author Mustafa Garip
 * @see tests/extension/forward_progress/README.md
 */

#include <SushiSYCL/forward_progress/forward_progress_guarantee.hpp>

using sycl::ext::oneapi::experimental::forward_progress_guarantee;

static_assert(forward_progress_guarantee{} == forward_progress_guarantee::concurrent);
static_assert(static_cast<int>(forward_progress_guarantee::parallel) == 1);
static_assert(static_cast<int>(forward_progress_guarantee::weakly_parallel) == 2);
