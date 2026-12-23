/**************************************************************************/
/* platform.hpp                                                           */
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
 * @file platform.hpp
 * @brief Declares the devices one driver serves.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <type_traits>
#include <vector>

#include <SushiSYCL/devices/aspect.hpp>
#include <SushiSYCL/devices/backend.hpp>
#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/devices/device_type.hpp>
#include <SushiSYCL/devices/text_reading.hpp>
#include <SushiSYCL/exceptions/failure.hpp>

namespace SushiSYCL::Api
{
    struct DeviceAccess;

    /// @brief Marks a question to a platform: a type with `return_type` and `read(platform)`.
    struct PlatformQuestion
    {
    };

    /// @brief Is a question that @p Text of the platform answers.
    template <PlatformText Text>
    struct PlatformTextQuestion : PlatformQuestion
    {
            using return_type = std::string;

            /// @brief Returns the answer of the platform numbered @p platform.
            static return_type read(std::size_t platform)
            {
                std::string text;
                require(read_text(text,
                                  [platform](TextRoom room, std::size_t& size)
                                  {
                                      return read_platform_text(platform, Text, room, size);
                                  }),
                        "a query of a platform");
                return text;
            }
    };
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        class device;

        namespace info
        {
            namespace platform
            {
                /// @brief Asks for the name of the platform.
                struct name
                    : SushiSYCL::Api::PlatformTextQuestion<SushiSYCL::Api::PlatformText::Name>
                {
                };

                /// @brief Asks for the maker of the platform.
                struct vendor
                    : SushiSYCL::Api::PlatformTextQuestion<SushiSYCL::Api::PlatformText::Vendor>
                {
                };

                /// @brief Asks for the version of the platform's driver.
                struct version
                    : SushiSYCL::Api::PlatformTextQuestion<SushiSYCL::Api::PlatformText::Version>
                {
                };
            } // namespace platform
        } // namespace info

        /// @brief Names one platform; copies name the same one.
        class platform
        {
            public:
                /// @brief Is the platform of the default device.
                inline platform();

                /// @brief Is the platform of the device @p selector rates highest.
                template <
                    typename DeviceSelector,
                    std::enable_if_t<
                        std::is_invocable_r_v<int, const DeviceSelector&, const device&>, int> = 0>
                explicit platform(const DeviceSelector& selector);

                /// @brief Returns the platforms with a device the program sees.
                [[nodiscard]] static inline std::vector<platform> get_platforms();

                /// @brief Returns the devices of the platform that are of @p type.
                [[nodiscard]] inline std::vector<device>
                get_devices(info::device_type type = info::device_type::all) const;

                /// @brief Returns the backend of the platform.
                [[nodiscard]] inline backend get_backend() const;

                /// @brief Returns whether every device of the platform has @p feature.
                [[nodiscard]] inline bool has(aspect feature) const;

                /// @brief Answers @p Param.
                template <typename Param>
                [[nodiscard]] typename Param::return_type get_info() const
                {
                    static_assert(std::is_base_of_v<SushiSYCL::Api::PlatformQuestion, Param>,
                                  "A platform answers the descriptors of info::platform.");
                    return Param::read(position_);
                }

                friend bool operator==(const platform& left, const platform& right) noexcept
                {
                    return left.position_ == right.position_;
                }

                friend bool operator!=(const platform& left, const platform& right) noexcept
                {
                    return !(left == right);
                }

            private:
                friend struct SushiSYCL::Api::DeviceAccess;
                friend struct std::hash<platform>;

                /// @brief Is the platform numbered @p position.
                struct Numbered
                {
                        std::size_t position; /**< Numbers the platform. */
                };

                explicit platform(Numbered numbered) noexcept : position_(numbered.position)
                {
                }

                std::size_t position_;
        };
    } // namespace sushisycl_v0
} // namespace sycl

/// @brief Hashes a platform; equal ones have equal hashes.
template <>
struct std::hash<sycl::platform>
{
        std::size_t operator()(const sycl::platform& platform) const noexcept
        {
            return std::hash<std::size_t>()(platform.position_);
        }
};

// A platform and its devices name each other; this header holds what the platform needs of them.
#include <SushiSYCL/devices/device.hpp>
