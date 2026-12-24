/**************************************************************************/
/* identity_descriptors.hpp                                               */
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
 * @file identity_descriptors.hpp
 * @brief Asks a device what tells it from every other one.
 * @author Mustafa Garip
 * @see modules/extension/intel_descriptors/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/devices/device_question.hpp>
#include <SushiSYCL/devices/text_reading.hpp>
#include <SushiSYCL/intel_descriptors/optional_answer.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::intel::info::device
        {
            /// @brief Asks for the place on the PCI bus, such as `0000:0a:00.0`.
            struct pci_address : SushiSYCL::Api::DeviceQuestion
            {
                    using return_type = std::string;

                    static constexpr const char* K_QUERY = "pci_address";

                    /// @brief Returns the answer of @p device.
                    static return_type read(SushiSYCL::Api::DeviceHandle device)
                    {
                        using SushiSYCL::Api::TextRoom;
                        std::string address;
                        SushiSYCL::Extension::require_feature(
                            SushiSYCL::Api::read_text(address,
                                                      [device](TextRoom room, std::size_t& size)
                                                      {
                                                          return SushiSYCL::Api::ask_text(
                                                              device, K_QUERY, room, size);
                                                      }),
                            K_QUERY);
                        return address;
                    }
            };

            /// @brief Asks for the 16 bytes that name this one device.
            struct uuid : SushiSYCL::Api::DeviceQuestion
            {
                    using return_type = std::array<unsigned char, 16>;

                    static constexpr const char* K_QUERY = "device_uuid";

                    /// @brief Returns the answer of @p device.
                    static return_type read(SushiSYCL::Api::DeviceHandle device)
                    {
                        std::array<std::uint64_t, 16> numbers{};
                        std::size_t size = 0;
                        SushiSYCL::Extension::require_feature(
                            SushiSYCL::Api::ask_numbers(device, K_QUERY,
                                                        {numbers.data(), numbers.size()}, size),
                            K_QUERY);
                        return_type bytes{};
                        for (std::size_t position = 0; position < bytes.size(); ++position)
                        {
                            bytes[position] = static_cast<unsigned char>(numbers[position]);
                        }
                        return bytes;
                    }
            };

            /// @brief Asks for the PCI number of the model.
            struct device_id : SushiSYCL::Extension::OptionalNumber<device_id, std::uint32_t>
            {
                    static constexpr const char* K_QUERY = "pci_device_id";
            };
        } // namespace ext::intel::info::device
    } // namespace sushisycl_v0
} // namespace sycl
