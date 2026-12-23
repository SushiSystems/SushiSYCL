/**************************************************************************/
/* device_question.hpp                                                    */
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
 * @file device_question.hpp
 * @brief Declares what a question to a device is built from.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/devices/text_reading.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    /// @brief Marks a question to a device: a type with `return_type` and `read(device)`.
    struct DeviceQuestion
    {
    };

    /// @brief Throws `errc::invalid` for a question named @p query the device does not know.
    inline void require_answer(Status status, const char* query)
    {
        if (status != Status::Ok)
        {
            throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                                  std::string("the device has no answer to '") + query + "'");
        }
    }

    /// @brief Is a question named `Question::K_QUERY` with a text for an answer.
    template <typename Question>
    struct TextQuestion : DeviceQuestion
    {
            using return_type = std::string;

            /// @brief Returns the answer of @p device.
            static return_type read(DeviceHandle device)
            {
                std::string text;
                require_answer(read_text(text,
                                         [device](TextRoom room, std::size_t& size)
                                         {
                                             return ask_text(device, Question::K_QUERY, room, size);
                                         }),
                               Question::K_QUERY);
                return text;
            }
    };

    /// @brief Is a question named `Question::K_QUERY` with a @p Number for an answer.
    template <typename Question, typename Number>
    struct NumberQuestion : DeviceQuestion
    {
            using return_type = Number;

            /// @brief Returns the answer of @p device.
            static return_type read(DeviceHandle device)
            {
                std::uint64_t answer = 0;
                require_answer(ask_number(device, Question::K_QUERY, answer), Question::K_QUERY);
                return static_cast<Number>(answer);
            }
    };

    /// @brief Is a question named `Question::K_QUERY` with yes or no for an answer.
    template <typename Question>
    struct FlagQuestion : DeviceQuestion
    {
            using return_type = bool;

            /// @brief Returns the answer of @p device.
            static return_type read(DeviceHandle device)
            {
                bool answer = false;
                require_answer(ask_flag(device, Question::K_QUERY, answer), Question::K_QUERY);
                return answer;
            }
    };

    /// @brief Returns the list of numbers @p device answers to the question named @p query.
    [[nodiscard]] inline std::vector<std::uint64_t> read_numbers(DeviceHandle device,
                                                                 const char* query)
    {
        std::size_t size = 0;
        require_answer(ask_numbers(device, query, {}, size), query);
        std::vector<std::uint64_t> numbers(size);
        require_answer(ask_numbers(device, query, {numbers.data(), numbers.size()}, size), query);
        return numbers;
    }

    /// @brief Is a question named `Question::K_QUERY` with a list of @p Element for an answer; the
    /// device gives their numbers.
    template <typename Question, typename Element>
    struct ListQuestion : DeviceQuestion
    {
            using return_type = std::vector<Element>;

            /// @brief Returns the answer of @p device.
            static return_type read(DeviceHandle device)
            {
                return_type elements;
                for (const std::uint64_t number : read_numbers(device, Question::K_QUERY))
                {
                    elements.push_back(static_cast<Element>(number));
                }
                return elements;
            }
    };
} // namespace SushiSYCL::Api
