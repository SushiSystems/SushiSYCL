/**************************************************************************/
/* multi_ptr_declaration.hpp                                              */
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
 * @file multi_ptr_declaration.hpp
 * @brief Declares `sycl::multi_ptr` for headers that only name it.
 * @author Mustafa Garip
 * @see modules/api/memory_spaces/README.md
 */

#pragma once

#include <SushiSYCL/atomics/address_space.hpp>
#include <SushiSYCL/memory_spaces/decorated.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        template <typename Element, access::address_space Space,
                  access::decorated IsDecorated = access::decorated::legacy>
        class multi_ptr;
    } // namespace sushisycl_v0
} // namespace sycl
