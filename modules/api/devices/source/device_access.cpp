/**************************************************************************/
/* device_access.cpp                                                      */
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
 * @file device_access.cpp
 * @brief Answers the questions of a program about the devices of the runtime.
 * @author Mustafa Garip
 */

#include <SushiSYCL/devices/device_access.hpp>

#include <algorithm>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/backend_interface/device_flag.hpp>
#include <SushiSYCL/device_info/device_query.hpp>
#include <SushiSYCL/library_boundary/at_boundary.hpp>
#include <SushiSYCL/runtime_root/process_runtime.hpp>
#include <SushiSYCL/runtime_root/runtime.hpp>
#include <SushiSYCL/runtime_root/runtime_device.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Api
{
    namespace
    {
        // A program casts between the two enumerations' numbers through ProcessorKind alone.
        static_assert(static_cast<std::uint32_t>(ProcessorKind::Cpu) ==
                          static_cast<std::uint32_t>(Runtime::DeviceKind::Cpu) &&
                      static_cast<std::uint32_t>(ProcessorKind::Gpu) ==
                          static_cast<std::uint32_t>(Runtime::DeviceKind::Gpu) &&
                      static_cast<std::uint32_t>(ProcessorKind::Accelerator) ==
                          static_cast<std::uint32_t>(Runtime::DeviceKind::Accelerator));

        /// @brief Writes as much of @p text as @p room takes, and its whole length into @p size.
        void write_text(std::string_view text, TextRoom room, std::size_t& size) noexcept
        {
            size = text.size();
            std::copy_n(text.data(), std::min(text.size(), room.capacity), room.text);
        }

        /// @brief Returns the answer of @p device to the question named @p query.
        template <typename Value>
        Result<Value> answer_of(DeviceHandle device, const char* query)
        {
            return Runtime::ask(device->device(), Runtime::DeviceQuery<Value>(query));
        }
    } // namespace

    Status count_devices(std::size_t& count) noexcept
    {
        return at_boundary("the count of devices",
                           [&]
                           {
                               count = Runtime::process_runtime().devices().size();
                               return Status::Ok;
                           });
    }

    Status device_at(std::size_t position, DeviceHandle& device) noexcept
    {
        return at_boundary("the search for a device",
                           [&]
                           {
                               const auto devices = Runtime::process_runtime().devices();
                               if (position >= devices.size())
                               {
                                   return Status::NoDevice;
                               }
                               device = devices[position].get();
                               return Status::Ok;
                           });
    }

    Status find_default_device(DeviceHandle& device) noexcept
    {
        return at_boundary("the choice of a device",
                           [&]
                           {
                               const Result<Runtime::RuntimeDevice*> found =
                                   Runtime::process_runtime().default_device();
                               if (!found)
                               {
                                   return found.status();
                               }
                               device = found.value();
                               return Status::Ok;
                           });
    }

    DeviceIdentity identify_device(DeviceHandle device) noexcept
    {
        return {device->backend().number(), static_cast<ProcessorKind>(device->kind()),
                device->platform()};
    }

    Status ask_flag(DeviceHandle device, const char* query, bool& answer) noexcept
    {
        return at_boundary("a query of a device",
                           [&]
                           {
                               const Result<bool> known = Runtime::ask_flag(
                                   device->device(), Runtime::DeviceQuery<bool>(query));
                               answer = known && known.value();
                               return known.status();
                           });
    }

    Status ask_number(DeviceHandle device, const char* query, std::uint64_t& answer) noexcept
    {
        return at_boundary("a query of a device",
                           [&]
                           {
                               const Result<std::uint64_t> known =
                                   answer_of<std::uint64_t>(device, query);
                               answer = known ? known.value() : 0;
                               return known.status();
                           });
    }

    Status ask_text(DeviceHandle device, const char* query, TextRoom room,
                    std::size_t& size) noexcept
    {
        return at_boundary(
            "a query of a device",
            [&]
            {
                const Result<std::string> known = answer_of<std::string>(device, query);
                write_text(known ? std::string_view(known.value()) : std::string_view(), room,
                           size);
                return known.status();
            });
    }

    Status ask_numbers(DeviceHandle device, const char* query, NumberRoom room,
                       std::size_t& size) noexcept
    {
        return at_boundary("a query of a device",
                           [&]
                           {
                               const Result<std::vector<std::uint64_t>> known =
                                   answer_of<std::vector<std::uint64_t>>(device, query);
                               size = known ? known.value().size() : 0;
                               if (known)
                               {
                                   std::copy_n(known.value().data(), std::min(size, room.capacity),
                                               room.numbers);
                               }
                               return known.status();
                           });
    }

    Status read_platform_text(std::size_t platform, PlatformText text, TextRoom room,
                              std::size_t& size) noexcept
    {
        return at_boundary("a query of a platform",
                           [&]
                           {
                               const auto platforms = Runtime::process_runtime().platforms();
                               if (platform >= platforms.size())
                               {
                                   return Status::NoDevice;
                               }
                               const Runtime::RuntimePlatform& found = platforms[platform];
                               switch (text)
                               {
                                   case PlatformText::Name:
                                       write_text(found.name, room, size);
                                       break;
                                   case PlatformText::Vendor:
                                       write_text(found.vendor, room, size);
                                       break;
                                   case PlatformText::Version:
                                       write_text(found.version, room, size);
                                       break;
                               }
                               return Status::Ok;
                           });
    }
} // namespace SushiSYCL::Api
