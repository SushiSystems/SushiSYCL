/**************************************************************************/
/* optional_answer.hpp                                                    */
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
 * @file optional_answer.hpp
 * @brief Asks a device a question whose aspect says whether it has an answer.
 * @author Mustafa Garip
 * @see modules/extension/intel_descriptors/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/devices/device_question.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Extension
{
    /// @brief Throws `errc::feature_not_supported` for a question named @p query without an answer.
    inline void require_feature(Status status, const char* query)
    {
        if (status != Status::Ok)
        {
            throw sycl::exception(sycl::make_error_code(sycl::errc::feature_not_supported),
                                  std::string("the device lacks the aspect of '") + query + "'");
        }
    }

    /// @brief Is a question named `Question::K_QUERY` with a @p Number for an answer, which only a
    /// device with its aspect has.
    template <typename Question, typename Number>
    struct OptionalNumber : Api::DeviceQuestion
    {
            using return_type = Number;

            /// @brief Returns the answer of @p device.
            static return_type read(Api::DeviceHandle device)
            {
                std::uint64_t answer = 0;
                require_feature(Api::ask_number(device, Question::K_QUERY, answer),
                                Question::K_QUERY);
                return static_cast<Number>(answer);
            }
    };
} // namespace SushiSYCL::Extension
