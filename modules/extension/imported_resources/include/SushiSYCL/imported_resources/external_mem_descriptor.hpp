/**************************************************************************/
/* external_mem_descriptor.hpp                                            */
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
 * @file external_mem_descriptor.hpp
 * @brief Declares what a program tells about memory of another interface.
 * @author Mustafa Garip
 * @see modules/extension/imported_resources/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/imported_resources/external_mem_handle_type.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Describes memory to import.
            /// @tparam ResourceType Is one of the types of `resource_handles.hpp`.
            template <typename ResourceType>
            struct external_mem_descriptor
            {
                    ResourceType external_resource;       /**< Names the memory. */
                    external_mem_handle_type handle_type; /**< Says what the handle is. */
                    std::size_t size_in_bytes;            /**< Counts the bytes allocated. */
            };
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
