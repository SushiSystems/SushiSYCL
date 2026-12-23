/**************************************************************************/
/* compile_multi_ptr_declaration.cpp                                      */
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
 * @file compile_multi_ptr_declaration.cpp
 * @brief Checks that a header may name a pointer it does not use.
 * @author Mustafa Garip
 * @see tests/api/memory_spaces/README.md
 */

#include <SushiSYCL/memory_spaces/multi_ptr_declaration.hpp>

#include <type_traits>

#include <SushiSYCL/memory_spaces/multi_ptr.hpp>

using sycl::access::address_space;

static_assert(std::is_same_v<
              sycl::multi_ptr<int, address_space::local_space>,
              sycl::multi_ptr<int, address_space::local_space, sycl::access::decorated::legacy>>);
