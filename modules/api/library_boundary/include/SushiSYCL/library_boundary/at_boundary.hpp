/**************************************************************************/
/* at_boundary.hpp                                                        */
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
 * @file at_boundary.hpp
 * @brief Keeps exceptions inside the library.
 * @author Mustafa Garip
 * @see modules/api/library_boundary/README.md
 */

#pragma once

#include <exception>
#include <new>
#include <utility>

#include <SushiSYCL/library_boundary/library_boundary_log_category.hpp>
#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/status/status_name.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Returns what @p work returns, or the status of the exception it threw.
     *
     * A program may use another C++ runtime than the library, so no exception passes between them.
     *
     * @param action Names what the exported function does, for the log.
     */
    template <typename Work>
    Status at_boundary(const char* action, Work&& work) noexcept
    {
        try
        {
            return std::forward<Work>(work)();
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
        catch (const std::exception& error)
        {
            SY_LOG_ERROR(K_LIBRARY_BOUNDARY_LOG_CATEGORY, "{} failed: {}; the caller gets {}",
                         action, error.what(), status_name(Status::BackendFailure));
            return Status::BackendFailure;
        }
    }
} // namespace SushiSYCL::Api
