/**************************************************************************/
/* final_data_callbacks.hpp                                               */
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
 * @file final_data_callbacks.hpp
 * @brief Hands over where the data of a buffer goes at its end.
 * @author Mustafa Garip
 * @see modules/api/buffer_requests/README.md
 */

#pragma once

namespace SushiSYCL::Api
{
    /// @brief Holds an object of the program that takes the data of a buffer at its end; the library
    /// reads nothing in it.
    struct FinalDataCallbacks
    {
            void* data = nullptr; /**< Points to the object. */
            bool (*is_wanted)(const void* data) noexcept =
                nullptr; /**< Says whether the data still has somewhere to go; null when it never
                              had. */
            void (*write)(void* data, const void* contents) noexcept =
                nullptr; /**< Copies the data from the host's copy to where it goes. */
            void (*destroy)(void* data) noexcept = nullptr; /**< Destroys the object. */
    };
} // namespace SushiSYCL::Api
