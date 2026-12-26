/**************************************************************************/
/* device.hpp                                                             */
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
 * @file device.hpp
 * @brief Declares one device.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <type_traits>
#include <vector>

#include <SushiSYCL/devices/aspect.hpp>
#include <SushiSYCL/devices/backend.hpp>
#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/devices/device_queries.hpp>
#include <SushiSYCL/devices/device_type.hpp>
#include <SushiSYCL/devices/partition_queries.hpp>
#include <SushiSYCL/devices/platform.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/failure.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi
        {
            enum class peer_access : std::uint32_t;

            namespace experimental
            {
                enum class architecture : std::uint64_t;
                enum class arch_category : std::uint8_t;
            } // namespace experimental
        } // namespace ext::oneapi

        /// @brief Names one device; copies name the same one.
        class device
        {
            public:
                /// @brief Is the default device.
                device() : handle_(nullptr)
                {
                    SushiSYCL::Api::require(SushiSYCL::Api::find_default_device(handle_),
                                            "the choice of a device");
                }

                /// @brief Is the device @p selector rates highest.
                /// @throws sycl::exception with `errc::runtime` when it rates none 0 or more.
                template <
                    typename DeviceSelector,
                    std::enable_if_t<
                        std::is_invocable_r_v<int, const DeviceSelector&, const device&>, int> = 0>
                explicit device(const DeviceSelector& selector) : handle_(nullptr)
                {
                    int best = -1;
                    for (const device& candidate : get_devices())
                    {
                        const int rating = selector(candidate);
                        if (rating > best)
                        {
                            best = rating;
                            handle_ = candidate.handle_;
                        }
                    }
                    if (handle_ == nullptr)
                    {
                        throw exception(make_error_code(errc::runtime),
                                        "the selector accepts none of the devices");
                    }
                }

                /// @brief Returns the devices the program sees that are of @p type.
                [[nodiscard]] static std::vector<device>
                get_devices(info::device_type type = info::device_type::all)
                {
                    std::vector<device> found;
                    if (type == info::device_type::automatic)
                    {
                        found.emplace_back();
                        return found;
                    }
                    std::size_t count = 0;
                    SushiSYCL::Api::require(SushiSYCL::Api::count_devices(count),
                                            "the search for devices");
                    for (std::size_t position = 0; position < count; ++position)
                    {
                        SushiSYCL::Api::DeviceHandle handle = nullptr;
                        SushiSYCL::Api::require(SushiSYCL::Api::device_at(position, handle),
                                                "the search for devices");
                        const device candidate(handle);
                        if (type == info::device_type::all ||
                            candidate.get_info<info::device::device_type>() == type)
                        {
                            found.push_back(candidate);
                        }
                    }
                    return found;
                }

                /// @brief Returns whether the device is a CPU.
                [[nodiscard]] bool is_cpu() const
                {
                    return has(aspect::cpu);
                }

                /// @brief Returns whether the device is a GPU.
                [[nodiscard]] bool is_gpu() const
                {
                    return has(aspect::gpu);
                }

                /// @brief Returns whether the device is another processor.
                [[nodiscard]] bool is_accelerator() const
                {
                    return has(aspect::accelerator);
                }

                /// @brief Returns the platform of the device.
                [[nodiscard]] platform get_platform() const
                {
                    return get_info<info::device::platform>();
                }

                /// @brief Returns the backend of the device.
                [[nodiscard]] backend get_backend() const noexcept
                {
                    return static_cast<backend>(SushiSYCL::Api::identify_device(handle_).backend);
                }

                /// @brief Returns whether the device has @p feature.
                [[nodiscard]] bool has(aspect feature) const
                {
                    return SushiSYCL::Api::has_aspect(handle_, feature);
                }

                /// @brief Returns whether the device's architecture is @p architecture. The module
                /// `extension/architectures` defines it.
                [[nodiscard]] bool ext_oneapi_architecture_is(
                    ext::oneapi::experimental::architecture architecture) const;

                /// @brief Returns whether the device's architecture belongs to @p category. The
                /// module `extension/architectures` defines it.
                [[nodiscard]] bool
                ext_oneapi_architecture_is(ext::oneapi::experimental::arch_category category) const;

                /// @brief Returns whether kernels on the device can use the USM of @p peer. The
                /// module `extension/peer_memory` defines this function and the next three.
                [[nodiscard]] bool ext_oneapi_can_access_peer(const device& peer) const;

                /// @brief Returns whether the device can do @p use in the USM of @p peer.
                [[nodiscard]] bool ext_oneapi_can_access_peer(const device& peer,
                                                              ext::oneapi::peer_access use) const;

                /// @brief Opens the USM of @p peer to the kernels of the device, and not the other
                /// way round.
                /// @throws sycl::exception with `errc::feature_not_supported` when they cannot reach
                /// it, and with `errc::invalid` when it is open.
                void ext_oneapi_enable_peer_access(const device& peer) const;

                /// @brief Closes the USM of @p peer to the kernels of the device.
                /// @throws sycl::exception with `errc::invalid` when it is not open.
                void ext_oneapi_disable_peer_access(const device& peer) const;

                /// @brief Answers @p Param.
                /// @throws sycl::exception with `errc::invalid` when the device has no answer.
                template <typename Param>
                [[nodiscard]] typename Param::return_type get_info() const
                {
                    static_assert(std::is_base_of_v<SushiSYCL::Api::DeviceQuestion, Param>,
                                  "A device answers the descriptors of info::device.");
                    return Param::read(handle_);
                }

                /// @brief Splits the device into parts of @p units compute units each.
                /// @throws sycl::exception with `errc::feature_not_supported`: no device can be split.
                template <info::partition_property Property,
                          std::enable_if_t<
                              Property == info::partition_property::partition_equally, int> = 0>
                [[nodiscard]] std::vector<device> create_sub_devices(std::size_t /*units*/) const
                {
                    refuse_split();
                }

                /// @brief Splits the device into parts of the given numbers of compute units.
                /// @throws sycl::exception with `errc::feature_not_supported`: no device can be split.
                template <info::partition_property Property,
                          std::enable_if_t<
                              Property == info::partition_property::partition_by_counts, int> = 0>
                [[nodiscard]] std::vector<device>
                create_sub_devices(const std::vector<std::size_t>& /*units*/) const
                {
                    refuse_split();
                }

                /// @brief Splits the device into parts whose units share the given memory.
                /// @throws sycl::exception with `errc::feature_not_supported`: no device can be split.
                template <info::partition_property Property,
                          std::enable_if_t<
                              Property == info::partition_property::partition_by_affinity_domain,
                              int> = 0>
                [[nodiscard]] std::vector<device>
                create_sub_devices(info::partition_affinity_domain /*memory*/) const
                {
                    refuse_split();
                }

                friend bool operator==(const device& left, const device& right) noexcept
                {
                    return left.handle_ == right.handle_;
                }

                friend bool operator!=(const device& left, const device& right) noexcept
                {
                    return !(left == right);
                }

            private:
                friend struct SushiSYCL::Api::DeviceAccess;
                friend struct std::hash<device>;

                /// @brief Is the device @p handle names.
                explicit device(SushiSYCL::Api::DeviceHandle handle) noexcept : handle_(handle)
                {
                }

                /// @brief Throws what a program gets that asks for parts of the device.
                [[noreturn]] static void refuse_split()
                {
                    throw exception(make_error_code(errc::feature_not_supported),
                                    "the device cannot be split into sub-devices");
                }

                SushiSYCL::Api::DeviceHandle handle_;
        };
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Joins the classes of SYCL with the handles of the library.
    struct DeviceAccess
    {
            /// @brief Returns the handle of @p device.
            [[nodiscard]] static DeviceHandle handle_of(const sycl::device& device) noexcept
            {
                return device.handle_;
            }

            /// @brief Returns the platform of the device @p handle names.
            [[nodiscard]] static sycl::platform platform_of(DeviceHandle handle) noexcept
            {
                return sycl::platform(sycl::platform::Numbered{identify_device(handle).platform});
            }
    };
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        inline platform info::device::platform::read(SushiSYCL::Api::DeviceHandle device)
        {
            return SushiSYCL::Api::DeviceAccess::platform_of(device);
        }

        inline device info::device::parent_device::read(SushiSYCL::Api::DeviceHandle /*device*/)
        {
            throw exception(make_error_code(errc::invalid), "the device is no part of another one");
        }

        inline platform::platform() : platform(device().get_platform())
        {
        }

        template <
            typename DeviceSelector,
            std::enable_if_t<std::is_invocable_r_v<int, const DeviceSelector&, const device&>, int>>
        platform::platform(const DeviceSelector& selector)
            : platform(device(selector).get_platform())
        {
        }

        inline std::vector<platform> platform::get_platforms()
        {
            std::vector<platform> found;
            for (const device& candidate : device::get_devices())
            {
                const platform owner = candidate.get_platform();
                bool is_known = false;
                for (const platform& known : found)
                {
                    is_known = is_known || known == owner;
                }
                if (!is_known)
                {
                    found.push_back(owner);
                }
            }
            return found;
        }

        inline std::vector<device> platform::get_devices(info::device_type type) const
        {
            std::vector<device> found;
            for (const device& candidate : device::get_devices(type))
            {
                if (candidate.get_platform() == *this)
                {
                    found.push_back(candidate);
                }
            }
            return found;
        }

        inline backend platform::get_backend() const
        {
            return get_devices().front().get_backend();
        }

        inline bool platform::has(aspect feature) const
        {
            for (const device& candidate : get_devices())
            {
                if (!candidate.has(feature))
                {
                    return false;
                }
            }
            return true;
        }
    } // namespace sushisycl_v0
} // namespace sycl

/// @brief Hashes a device; equal ones have equal hashes.
template <>
struct std::hash<sycl::device>
{
        std::size_t operator()(const sycl::device& device) const noexcept
        {
            return std::hash<SushiSYCL::Api::DeviceHandle>()(device.handle_);
        }
};
