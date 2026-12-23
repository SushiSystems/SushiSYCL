/**************************************************************************/
/* region_access.hpp                                                      */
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
 * @file region_access.hpp
 * @brief Says how one memory's copy of some bytes is used.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

#include <SushiSYCL/shared_buffer/byte_range.hpp>
#include <SushiSYCL/shared_buffer/memory_id.hpp>

namespace SushiSYCL::Api
{
    /// @brief Names bytes of a buffer in one memory and says whether they are written there.
    struct RegionAccess
    {
            ByteRange bytes;                 /**< Names the bytes. */
            MemoryId memory = K_HOST_MEMORY; /**< Names the copy that is used. */
            bool writes = false;             /**< Says whether they are written. */
    };
} // namespace SushiSYCL::Api
