/**************************************************************************/
/* context.hpp                                                            */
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
 * @file context.hpp
 * @brief Declares a set of devices whose memory and events work together.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

#include <SushiSYCL/devices/backend.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/devices/platform.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/exception_list.hpp>
#include <SushiSYCL/properties/property_list.hpp>

namespace SushiSYCL::Api
{
    struct ContextAccess;

    /// @brief Marks a question to a context: a type with `return_type` and `read(context)`.
    struct ContextQuestion
    {
    };
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Holds devices of one platform; copies share them.
        class context
        {
            public:
                /// @brief Holds the default device.
                explicit context(const property_list& properties = {})
                    : context(async_handler(), properties)
                {
                }

                /// @brief Holds the default device; @p handler takes the failures of its queues.
                explicit context(async_handler handler, const property_list& properties = {})
                    : context(device(), std::move(handler), properties)
                {
                }

                /// @brief Holds @p only.
                explicit context(const device& only, const property_list& properties = {})
                    : context(only, async_handler(), properties)
                {
                }

                /// @brief Holds @p only; @p handler takes the failures of its queues.
                explicit context(const device& only, async_handler handler,
                                 const property_list& properties = {})
                    : context(std::vector<device>{only}, std::move(handler), properties)
                {
                }

                /// @brief Holds the devices of @p owner.
                explicit context(const platform& owner, const property_list& properties = {})
                    : context(owner, async_handler(), properties)
                {
                }

                /// @brief Holds the devices of @p owner; @p handler takes the failures of their
                /// queues.
                explicit context(const platform& owner, async_handler handler,
                                 const property_list& properties = {})
                    : context(owner.get_devices(), std::move(handler), properties)
                {
                }

                /// @brief Holds @p devices.
                explicit context(const std::vector<device>& devices,
                                 const property_list& properties = {})
                    : context(devices, async_handler(), properties)
                {
                }

                /// @brief Holds @p devices; @p handler takes the failures of their queues.
                /// @throws sycl::exception with `errc::invalid` for devices of two platforms, or
                /// none.
                explicit context(const std::vector<device>& devices, async_handler handler,
                                 const property_list& properties = {})
                {
                    if (devices.empty())
                    {
                        throw exception(make_error_code(errc::invalid), "a context needs a device");
                    }
                    for (const device& member : devices)
                    {
                        if (member.get_platform() != devices.front().get_platform())
                        {
                            throw exception(make_error_code(errc::invalid),
                                            "the devices of a context belong to one platform");
                        }
                    }
                    record_ = std::make_shared<const Record>(
                        Record{devices, std::move(handler), properties});
                }

                /// @brief Returns the backend of the devices.
                [[nodiscard]] backend get_backend() const noexcept
                {
                    return record_->devices.front().get_backend();
                }

                /// @brief Returns the platform of the devices.
                [[nodiscard]] platform get_platform() const
                {
                    return record_->devices.front().get_platform();
                }

                /// @brief Returns the devices.
                [[nodiscard]] std::vector<device> get_devices() const
                {
                    return record_->devices;
                }

                /// @brief Answers @p Param.
                template <typename Param>
                [[nodiscard]] typename Param::return_type get_info() const
                {
                    static_assert(std::is_base_of_v<SushiSYCL::Api::ContextQuestion, Param>,
                                  "A context answers the descriptors of info::context.");
                    return Param::read(*this);
                }

                /// @brief Returns whether the context was made with a @p Property.
                template <typename Property>
                [[nodiscard]] bool has_property() const noexcept
                {
                    return record_->properties.template has_property<Property>();
                }

                /// @brief Returns the @p Property the context was made with.
                /// @throws sycl::exception with `errc::invalid` without one.
                template <typename Property>
                [[nodiscard]] Property get_property() const
                {
                    if (!has_property<Property>())
                    {
                        throw exception(make_error_code(errc::invalid),
                                        "the context has no such property");
                    }
                    return record_->properties.template get_property<Property>();
                }

                friend bool operator==(const context& left, const context& right) noexcept
                {
                    return left.record_ == right.record_;
                }

                friend bool operator!=(const context& left, const context& right) noexcept
                {
                    return !(left == right);
                }

            private:
                friend struct SushiSYCL::Api::ContextAccess;
                friend struct std::hash<context>;

                /// @brief Holds what the copies of a context share.
                struct Record
                {
                        std::vector<device> devices; /**< Lists the devices; never empty. */
                        async_handler handler;       /**< Takes failures; may be empty. */
                        property_list properties;    /**< Holds the properties. */
                };

                std::shared_ptr<const Record> record_;
        };

        namespace info
        {
            namespace context
            {
                /// @brief Asks for the platform of the context.
                struct platform : SushiSYCL::Api::ContextQuestion
                {
                        using return_type = sycl::platform;

                        /// @brief Returns the answer of @p asked.
                        static return_type read(const sycl::context& asked)
                        {
                            return asked.get_platform();
                        }
                };

                /// @brief Asks for the devices of the context.
                struct devices : SushiSYCL::Api::ContextQuestion
                {
                        using return_type = std::vector<sycl::device>;

                        /// @brief Returns the answer of @p asked.
                        static return_type read(const sycl::context& asked)
                        {
                            return asked.get_devices();
                        }
                };
            } // namespace context
        } // namespace info

        inline exception::exception(context where, std::error_code code, const std::string& what)
            : code_(code),
              what_(std::make_shared<const std::string>(what)),
              context_(std::make_shared<const context>(std::move(where)))
        {
        }

        inline exception::exception(context where, std::error_code code, const char* what)
            : exception(std::move(where), code, std::string(what))
        {
        }

        inline exception::exception(context where, std::error_code code)
            : exception(std::move(where), code, code.message())
        {
        }

        inline context exception::get_context() const
        {
            if (!has_context())
            {
                throw exception(make_error_code(errc::invalid),
                                "the exception belongs to no context");
            }
            return *context_;
        }
    } // namespace sushisycl_v0
} // namespace sycl

/// @brief Hashes a context; equal ones have equal hashes.
template <>
struct std::hash<sycl::context>
{
        std::size_t operator()(const sycl::context& context) const noexcept
        {
            return std::hash<std::shared_ptr<const sycl::context::Record>>()(context.record_);
        }
};
