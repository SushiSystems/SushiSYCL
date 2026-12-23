/**************************************************************************/
/* device_access.hpp                                                      */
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
 * @file device_access.hpp
 * @brief Declares the library functions that list the devices and answer questions about them.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/version/export.hpp>

namespace SushiSYCL::Runtime
{
    class RuntimeDevice;
} // namespace SushiSYCL::Runtime

namespace SushiSYCL::Api
{
    /// @brief Names a device of the process; it stays valid until the process ends.
    using DeviceHandle = Runtime::RuntimeDevice*;

    /// @brief Says what kind of processor a device is.
    enum class ProcessorKind : std::uint32_t
    {
        Cpu,         /**< The CPU of the host. */
        Gpu,         /**< A graphics processor. */
        Accelerator, /**< Any other processor. */
    };

    /// @brief Holds what the library knows of every device.
    struct DeviceIdentity
    {
            std::uint32_t backend = 0;               /**< Holds the backend's number. */
            ProcessorKind kind = ProcessorKind::Cpu; /**< Says what kind of processor it is. */
            std::size_t platform = 0;                /**< Numbers its platform. */
    };

    /// @brief Names a text of a platform.
    enum class PlatformText : std::uint32_t
    {
        Name,    /**< The name of the platform. */
        Vendor,  /**< Its maker. */
        Version, /**< The version of its driver. */
    };

    /// @brief Holds the room a caller has for a text.
    struct TextRoom
    {
            char* text = nullptr;     /**< Points to the room; the text gets no final zero. */
            std::size_t capacity = 0; /**< Counts its characters. */
    };

    /// @brief Holds the room a caller has for a list of numbers.
    struct NumberRoom
    {
            std::uint64_t* numbers = nullptr; /**< Points to the room. */
            std::size_t capacity = 0;         /**< Counts its numbers. */
    };

    /// @brief Counts the devices the program sees.
    [[nodiscard]] SUSHISYCL_API Status count_devices(std::size_t& count) noexcept;

    /// @brief Finds the device at @p position, which is lower than the count.
    [[nodiscard]] SUSHISYCL_API Status device_at(std::size_t position,
                                                 DeviceHandle& device) noexcept;

    /// @brief Finds the device a program gets when it names none, or returns `Status::NoDevice`.
    [[nodiscard]] SUSHISYCL_API Status find_default_device(DeviceHandle& device) noexcept;

    /// @brief Says what @p device is.
    [[nodiscard]] SUSHISYCL_API DeviceIdentity identify_device(DeviceHandle device) noexcept;

    /// @brief Answers the yes-or-no question named @p query, or returns `Status::Unsupported` for
    /// one the device does not know.
    [[nodiscard]] SUSHISYCL_API Status ask_flag(DeviceHandle device, const char* query,
                                                bool& answer) noexcept;

    /// @brief Answers the question named @p query with a number, as `ask_flag` does.
    [[nodiscard]] SUSHISYCL_API Status ask_number(DeviceHandle device, const char* query,
                                                  std::uint64_t& answer) noexcept;

    /// @brief Answers the question named @p query with a text, as `ask_flag` does.
    /// @param size Gets the length of the text, of which as much is written as there is room for.
    [[nodiscard]] SUSHISYCL_API Status ask_text(DeviceHandle device, const char* query,
                                                TextRoom room, std::size_t& size) noexcept;

    /// @brief Answers the question named @p query with a list of numbers, as `ask_flag` does.
    /// @param size Gets the length of the list, of which as much is written as there is room for.
    [[nodiscard]] SUSHISYCL_API Status ask_numbers(DeviceHandle device, const char* query,
                                                   NumberRoom room, std::size_t& size) noexcept;

    /// @brief Reads @p text of the platform numbered @p platform, as `ask_text` does.
    [[nodiscard]] SUSHISYCL_API Status read_platform_text(std::size_t platform, PlatformText text,
                                                          TextRoom room,
                                                          std::size_t& size) noexcept;
} // namespace SushiSYCL::Api
