/**************************************************************************/
/* external_resource.hpp                                                  */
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
 * @file external_resource.hpp
 * @brief Declares how another interface of the GPU names an object it shares.
 * @author Mustafa Garip
 * @see modules/runtime/external_resources/README.md
 */

#pragma once

namespace SushiSYCL::Runtime
{
    /// @brief Names a shared object as the platform does; the kind beside it says which field counts.
    struct ExternalResource
    {
            void* handle = nullptr;     /**< Is an NT handle of Windows, or null. */
            const void* name = nullptr; /**< Is the name of an NT object, or null. */
            int file_descriptor = -1;   /**< Is a file descriptor of Linux, or -1. */
    };
} // namespace SushiSYCL::Runtime
