/**************************************************************************/
/* partition_queries.hpp                                                  */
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
 * @file partition_queries.hpp
 * @brief Declares the questions about the parts of a device; no device can be split.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <cstdint>
#include <vector>

#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/devices/device_question.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        class device;

        namespace info
        {
            /// @brief Names a way to split a device.
            enum class partition_property : std::uint8_t
            {
                no_partition,                 /**< Not at all. */
                partition_equally,            /**< Into parts of one size. */
                partition_by_counts,          /**< Into parts of the sizes the program gives. */
                partition_by_affinity_domain, /**< Into parts that share a memory. */
            };

            /// @brief Names the memory the units of a part share.
            enum class partition_affinity_domain : std::uint8_t
            {
                not_applicable,     /**< None; the device was not split by a memory. */
                numa,               /**< The memory of a NUMA node. */
                L4_cache,           /**< A cache of level 4. */
                L3_cache,           /**< A cache of level 3. */
                L2_cache,           /**< A cache of level 2. */
                L1_cache,           /**< A cache of level 1. */
                next_partitionable, /**< The first of these that splits the device. */
            };

            namespace device
            {
                /// @brief Asks for the device this one is a part of.
                struct parent_device : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = sycl::device;

                        /// @brief Is refused, since no device is a part of another.
                        /// @throws sycl::exception with `errc::invalid`.
                        static inline return_type read(SushiSYCL::Api::DeviceHandle device);
                };

                /// @brief Asks how many parts a split of the device gives at most.
                struct partition_max_sub_devices : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = std::uint32_t;

                        /// @brief Returns 0.
                        static return_type read(SushiSYCL::Api::DeviceHandle /*device*/) noexcept
                        {
                            return 0;
                        }
                };

                /// @brief Asks in which ways the device can be split.
                struct partition_properties : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = std::vector<info::partition_property>;

                        /// @brief Returns no way.
                        static return_type read(SushiSYCL::Api::DeviceHandle /*device*/)
                        {
                            return {};
                        }
                };

                /// @brief Asks by which memories the device can be split.
                struct partition_affinity_domains : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = std::vector<info::partition_affinity_domain>;

                        /// @brief Returns no memory.
                        static return_type read(SushiSYCL::Api::DeviceHandle /*device*/)
                        {
                            return {};
                        }
                };

                /// @brief Asks in which way the device came out of another.
                struct partition_type_property : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = info::partition_property;

                        /// @brief Returns `no_partition`.
                        static return_type read(SushiSYCL::Api::DeviceHandle /*device*/) noexcept
                        {
                            return return_type::no_partition;
                        }
                };

                /// @brief Asks which memory the units of the device share as a part of another.
                struct partition_type_affinity_domain : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = info::partition_affinity_domain;

                        /// @brief Returns `not_applicable`.
                        static return_type read(SushiSYCL::Api::DeviceHandle /*device*/) noexcept
                        {
                            return return_type::not_applicable;
                        }
                };
            } // namespace device
        } // namespace info
    } // namespace sushisycl_v0
} // namespace sycl
