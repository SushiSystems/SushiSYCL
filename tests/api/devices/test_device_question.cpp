/**************************************************************************/
/* test_device_question.cpp                                               */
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
 * @file test_device_question.cpp
 * @brief Checks that a question nobody answers throws, whatever its answer would be.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/device_question.hpp>

#include <gtest/gtest.h>

#include <cstdint>

#include <SushiSYCL/devices/device.hpp>

namespace
{
    /// @brief Names a question no device answers.
    constexpr const char* K_UNKNOWN = "no such question";

    /// @brief Asks for a text.
    struct UnknownText : SushiSYCL::Api::TextQuestion<UnknownText>
    {
            static constexpr const char* K_QUERY = K_UNKNOWN;
    };

    /// @brief Asks for a number.
    struct UnknownNumber : SushiSYCL::Api::NumberQuestion<UnknownNumber, std::uint32_t>
    {
            static constexpr const char* K_QUERY = K_UNKNOWN;
    };

    /// @brief Asks for yes or no.
    struct UnknownFlag : SushiSYCL::Api::FlagQuestion<UnknownFlag>
    {
            static constexpr const char* K_QUERY = K_UNKNOWN;
    };

    /// @brief Asks for a list.
    struct UnknownList : SushiSYCL::Api::ListQuestion<UnknownList, std::uint32_t>
    {
            static constexpr const char* K_QUERY = K_UNKNOWN;
    };

    /// @brief Expects the host's device to refuse the question @p Question.
    template <typename Question>
    void expect_no_answer()
    {
        const sycl::device cpu = sycl::device::get_devices(sycl::info::device_type::cpu).front();
        try
        {
            static_cast<void>(cpu.get_info<Question>());
            ADD_FAILURE() << "the device answered";
        }
        catch (const sycl::exception& error)
        {
            EXPECT_EQ(error.code(), sycl::errc::invalid);
        }
    }
} // namespace

TEST(Medium_DeviceQuestion, ThrowsWithoutAnAnswer)
{
    expect_no_answer<UnknownText>();
    expect_no_answer<UnknownNumber>();
    expect_no_answer<UnknownFlag>();
    expect_no_answer<UnknownList>();
}
