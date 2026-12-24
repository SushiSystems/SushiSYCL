/**************************************************************************/
/* level_zero_errors.cpp                                                  */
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
 * @file level_zero_errors.cpp
 * @brief Logs a failed call of Level Zero with its number.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "level_zero_errors.hpp"

#include <cstdint>

#include <SushiLog/text/value_text.hpp>
#include <SushiSYCL/level_zero/level_zero_status.hpp>
#include <SushiSYCL/logging/log.hpp>

#include "level_zero_log_category.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    Status checked(const char* name, int error)
    {
        if (error != 0)
        {
            SY_LOG_ERROR(K_LEVEL_ZERO_LOG_CATEGORY, "{} failed with 0x{}; the command is refused",
                         name, SushiLog::hex(static_cast<std::uint32_t>(error), 8));
        }
        return level_zero_status(error);
    }
} // namespace SushiSYCL::LevelZeroBackend
