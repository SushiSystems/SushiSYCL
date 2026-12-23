/**************************************************************************/
/* text_reading.hpp                                                       */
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
 * @file text_reading.hpp
 * @brief Declares how a program takes a text of any length from the library.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <cstddef>
#include <string>

#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Reads a text with one call when it is short, and with two when it is not.
     *
     * @param read Called with a `TextRoom` and a `std::size_t&` for the length; returns a `Status`.
     */
    template <typename Read>
    Status read_text(std::string& text, const Read& read)
    {
        char near_by[128];
        std::size_t size = 0;
        const Status status = read(TextRoom{near_by, sizeof(near_by)}, size);
        if (status != Status::Ok || size <= sizeof(near_by))
        {
            text.assign(near_by, status == Status::Ok ? size : 0);
            return status;
        }
        text.resize(size);
        return read(TextRoom{text.data(), text.size()}, size);
    }
} // namespace SushiSYCL::Api
