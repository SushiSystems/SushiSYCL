/**************************************************************************/
/* compile_gpu_range_group.cpp                                            */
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
 * @file compile_gpu_range_group.cpp
 * @brief Checks that a group of a plain range holds whole sub-groups of every GPU.
 * @author Mustafa Garip
 * @see tests/device/target_contract/README.md
 */

#include <SushiSYCL/target_contract/gpu_range_group.hpp>

// The widest sub-group of a target has 32 work-items.
static_assert(SushiSYCL::K_GPU_RANGE_GROUP_SIZE % 32 == 0);

static_assert(SushiSYCL::range_group_size(0) == 1);
static_assert(SushiSYCL::range_group_size(255) == 255);
static_assert(SushiSYCL::range_group_size(256) == 256);
static_assert(SushiSYCL::range_group_size(257) == 256);

static_assert(SushiSYCL::fills_range_groups(0));
static_assert(SushiSYCL::fills_range_groups(1));
static_assert(SushiSYCL::fills_range_groups(255));
static_assert(SushiSYCL::fills_range_groups(256));
static_assert(!SushiSYCL::fills_range_groups(257));
static_assert(SushiSYCL::fills_range_groups(512));
