/**************************************************************************/
/* log.hpp                                                                */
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
 * @file log.hpp
 * @brief Declares the SY_LOG macros, SushiSYCL's front over SushiLog.
 * @author Mustafa Garip
 * @see modules/foundation/logging/README.md
 */

#pragma once

#include <SushiLog/log/log_front.hpp>

#include <SushiSYCL/logging/sushisycl_log_project.hpp>

#if !defined(SY_ENABLE_LOGGING)
/// @brief Turns every call below ERROR off in a translation unit when defined as 0.
#define SY_ENABLE_LOGGING 1
#endif

namespace SushiSYCL
{
    /// @brief Holds this translation unit's ceiling: ERROR when logging is off, DEBUG under
    /// NDEBUG, TRACE otherwise.
    [[maybe_unused]] static constexpr SushiLog::LogLevel K_LOG_LEVEL_FLOOR =
        SushiLog::log_level_ceiling(SY_ENABLE_LOGGING != 0);
} // namespace SushiSYCL

/// @brief Logs at a level in a category through this translation unit's ceiling.
#define SY_LOG_AT(level, category, ...)                                                            \
    SL_LOG_FRONT_AT(::SushiSYCL::K_LOG_LEVEL_FLOOR, level, category, __VA_ARGS__)

/// @brief Logs step-by-step flow, for a developer chasing one bug.
#define SY_LOG_TRACE(category, ...) SY_LOG_AT(::SushiLog::LogLevel::Trace, category, __VA_ARGS__)

/// @brief Logs internal state at a decision point.
#define SY_LOG_DEBUG(category, ...) SY_LOG_AT(::SushiLog::LogLevel::Debug, category, __VA_ARGS__)

/// @brief Logs a lifecycle event an operator cares about.
#define SY_LOG_INFO(category, ...) SY_LOG_AT(::SushiLog::LogLevel::Info, category, __VA_ARGS__)

/// @brief Logs a recovery or a fallback, with what the program does next.
#define SY_LOG_WARN(category, ...) SY_LOG_AT(::SushiLog::LogLevel::Warn, category, __VA_ARGS__)

/// @brief Logs a failed operation whose caller sees a failure status.
#define SY_LOG_ERROR(category, ...) SY_LOG_AT(::SushiLog::LogLevel::Error, category, __VA_ARGS__)

/// @brief Logs why the process cannot continue, just before it ends.
#define SY_LOG_FATAL(category, ...) SY_LOG_AT(::SushiLog::LogLevel::Fatal, category, __VA_ARGS__)
