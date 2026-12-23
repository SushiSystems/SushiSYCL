/**************************************************************************/
/* kept_contents.hpp                                                      */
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
 * @file kept_contents.hpp
 * @brief Takes the final data of a buffer.
 * @author Mustafa Garip
 * @see tests/api/shared_buffer/README.md
 */

#pragma once

#include <cstddef>
#include <cstring>

#include <SushiSYCL/buffer_requests/final_data_callbacks.hpp>

/// @brief Says what happened to the final data of a buffer, which it outlives.
struct KeptContents
{
        void* destination = nullptr; /**< Points to where the data goes. */
        std::size_t size = 0;        /**< Counts its bytes. */
        bool is_wanted = true;       /**< Says whether the program still wants it. */
        int written = 0;             /**< Counts how often it has come. */
        int destroyed = 0;           /**< Counts how often a buffer has let go of this. */

        /// @brief Returns the callbacks that bring the data here.
        SushiSYCL::Api::FinalDataCallbacks callbacks()
        {
            return {this,
                    [](const void* data) noexcept
                    {
                        return static_cast<const KeptContents*>(data)->is_wanted;
                    },
                    [](void* data, const void* contents) noexcept
                    {
                        auto& self = *static_cast<KeptContents*>(data);
                        ++self.written;
                        std::memmove(self.destination, contents, self.size);
                    },
                    [](void* data) noexcept
                    {
                        ++static_cast<KeptContents*>(data)->destroyed;
                    }};
        }
};
