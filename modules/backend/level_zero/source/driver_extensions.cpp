/**************************************************************************/
/* driver_extensions.cpp                                                  */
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
 * @file driver_extensions.cpp
 * @brief Reads the list of extensions a driver gives.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "driver_extensions.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace SushiSYCL::LevelZeroBackend
{
    bool has_extension(const LevelZeroApi& api, void* driver, std::string_view name)
    {
        std::uint32_t count = 0;
        if (api.driver_get_extensions(driver, &count, nullptr) != 0)
        {
            return false;
        }
        std::vector<ExtensionProperties> extensions(count);
        if (api.driver_get_extensions(driver, &count, extensions.data()) != 0)
        {
            return false;
        }
        return std::ranges::any_of(extensions,
                                   [name](const ExtensionProperties& extension)
                                   {
                                       return std::string_view(extension.name.data()) == name;
                                   });
    }
} // namespace SushiSYCL::LevelZeroBackend
