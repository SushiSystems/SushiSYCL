/**************************************************************************/
/* compile_own_object.cpp                                                 */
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
 * @file compile_own_object.cpp
 * @brief Checks that a class implements an interface through `OwnObject` alone.
 * @author Mustafa Garip
 * @see tests/runtime/backend_interface/README.md
 */

#include <SushiSYCL/backend_interface/own_object.hpp>

#include <type_traits>

#include <SushiSYCL/backend_interface/backend_object.hpp>

namespace
{
    /// @brief Says whose it is through the base.
    class OwnedPart final
        : public SushiSYCL::Runtime::OwnObject<OwnedPart, SushiSYCL::Runtime::BackendObject>
    {
    };
} // namespace

static_assert(!std::is_abstract_v<OwnedPart>);
static_assert(std::is_abstract_v<SushiSYCL::Runtime::BackendObject>);
