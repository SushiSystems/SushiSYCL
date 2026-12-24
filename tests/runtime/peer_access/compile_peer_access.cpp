/**************************************************************************/
/* compile_peer_access.cpp                                                */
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
 * @file compile_peer_access.cpp
 * @brief Checks the shape of the access to another device's memory.
 * @author Mustafa Garip
 * @see tests/runtime/peer_access/README.md
 */

#include <SushiSYCL/peer_access/peer_access.hpp>

#include <type_traits>

using SushiSYCL::Runtime::PeerAccessCapability;
using SushiSYCL::Runtime::PeerReach;

static_assert(std::is_abstract_v<PeerAccessCapability>);
static_assert(std::has_virtual_destructor_v<PeerAccessCapability>);
static_assert(PeerAccessCapability::K_CAPABILITY_NAME == "peer_access");
static_assert(static_cast<int>(PeerReach::Memory) == 0);
static_assert(static_cast<int>(PeerReach::Atomics) == 1);
