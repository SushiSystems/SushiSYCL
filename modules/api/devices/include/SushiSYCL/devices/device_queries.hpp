/**************************************************************************/
/* device_queries.hpp                                                     */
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
 * @file device_queries.hpp
 * @brief Declares the questions `sycl::device::get_info` answers.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <type_traits>
#include <vector>

#include <SushiSYCL/devices/aspect.hpp>
#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/devices/device_type.hpp>
#include <SushiSYCL/devices/text_reading.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/index_space/range.hpp>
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

    /// @brief Returns whether @p device has @p feature; it lacks one nobody can tell of.
    [[nodiscard]] inline bool has_aspect(DeviceHandle device, sycl::aspect feature) noexcept
    {
        const ProcessorKind kind = identify_device(device).kind;
        switch (feature)
        {
            case sycl::aspect::cpu: return kind == ProcessorKind::Cpu;
            case sycl::aspect::gpu: return kind == ProcessorKind::Gpu;
            case sycl::aspect::accelerator: return kind == ProcessorKind::Accelerator;
            default: break;
        }
        const auto position = static_cast<std::size_t>(feature);
        bool answer = false;
        return position < K_ASPECT_COUNT &&
               ask_flag(device, K_ASPECT_QUERIES[position], answer) == Status::Ok && answer;
    }
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        class platform;

        namespace info
        {
            namespace device
            {
                /// @brief Asks what kind of device it is.
                struct device_type : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = info::device_type;

                        /// @brief Returns the answer of @p device.
                        static return_type read(SushiSYCL::Api::DeviceHandle device)
                        {
                            return SushiSYCL::Api::device_type_of(
                                SushiSYCL::Api::identify_device(device).kind);
                        }
                };

                /// @brief Asks how many bits the largest type of SYCL has, which is what its elements
                /// are aligned to; a part of a buffer may begin at any element.
                struct mem_base_addr_align : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = std::uint32_t;

                        /// @brief Returns the bits of a vector of 16 `double`s.
                        static return_type read(SushiSYCL::Api::DeviceHandle /*device*/)
                        {
                            return 16 * 64;
                        }
                };

                /// @brief Asks which aspects the device has.
                struct aspects : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = std::vector<sycl::aspect>;

                        /// @brief Returns the answer of @p device.
                        static return_type read(SushiSYCL::Api::DeviceHandle device)
                        {
                            return_type found;
                            for (std::size_t position = 0;
                                 position < SushiSYCL::Api::K_ASPECT_COUNT; ++position)
                            {
                                const auto feature = static_cast<sycl::aspect>(position);
                                if (SushiSYCL::Api::has_aspect(device, feature))
                                {
                                    found.push_back(feature);
                                }
                            }
                            return found;
                        }
                };

                /// @brief Asks for the platform of the device.
                struct platform : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = sycl::platform;

                        /// @brief Returns the answer of @p device.
                        static inline return_type read(SushiSYCL::Api::DeviceHandle device);
                };

                /// @brief Asks for the name of the device.
                struct name : SushiSYCL::Api::TextQuestion<name>
                {
                        static constexpr const char* K_QUERY = "name";
                };

                /// @brief Asks for the maker of the device.
                struct vendor : SushiSYCL::Api::TextQuestion<vendor>
                {
                        static constexpr const char* K_QUERY = "vendor";
                };

                /// @brief Asks for the version of the driver.
                struct driver_version : SushiSYCL::Api::TextQuestion<driver_version>
                {
                        static constexpr const char* K_QUERY = "driver_version";
                };

                /// @brief Asks how many units compute at once.
                struct max_compute_units
                    : SushiSYCL::Api::NumberQuestion<max_compute_units, std::uint32_t>
                {
                        static constexpr const char* K_QUERY = "max_compute_units";
                };

                /// @brief Asks for the size of a pointer, in bits.
                struct address_bits : SushiSYCL::Api::NumberQuestion<address_bits, std::uint32_t>
                {
                        static constexpr const char* K_QUERY = "address_bits";
                };

                /// @brief Asks for the size of the device's memory, in bytes.
                struct global_mem_size
                    : SushiSYCL::Api::NumberQuestion<global_mem_size, std::uint64_t>
                {
                        static constexpr const char* K_QUERY = "global_mem_size";
                };

                /// @brief Asks for the largest single allocation, in bytes.
                struct max_mem_alloc_size
                    : SushiSYCL::Api::NumberQuestion<max_mem_alloc_size, std::uint64_t>
                {
                        static constexpr const char* K_QUERY = "max_mem_alloc_size";
                };

                /// @brief Asks how many work-items a work-group holds at most.
                struct max_work_group_size
                    : SushiSYCL::Api::NumberQuestion<max_work_group_size, std::size_t>
                {
                        static constexpr const char* K_QUERY = "max_work_group_size";
                };

                /// @brief Asks how many dimensions a launch has at most.
                struct max_work_item_dimensions : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = std::uint32_t;

                        /// @brief Returns 3, the most the specification has.
                        static return_type read(SushiSYCL::Api::DeviceHandle /*device*/)
                        {
                            return 3;
                        }
                };

                /// @brief Asks how many work-items each dimension of a work-group holds at most.
                template <int Dimensions = 3>
                struct max_work_item_sizes : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = range<Dimensions>;

                        /// @brief Returns the answer of @p device for its fastest dimensions.
                        static return_type read(SushiSYCL::Api::DeviceHandle device)
                        {
                            constexpr const char* K_QUERY = "max_work_item_sizes";
                            const std::vector<std::uint64_t> sizes =
                                SushiSYCL::Api::read_numbers(device, K_QUERY);
                            if (sizes.size() != 3)
                            {
                                SushiSYCL::Api::require_answer(SushiSYCL::Status::Unsupported,
                                                               K_QUERY);
                            }
                            const auto slices = static_cast<std::size_t>(sizes.front());
                            const auto rows = static_cast<std::size_t>(sizes[1]);
                            const auto columns = static_cast<std::size_t>(sizes.back());
                            if constexpr (Dimensions == 1)
                            {
                                return {columns};
                            }
                            else if constexpr (Dimensions == 2)
                            {
                                return {rows, columns};
                            }
                            else
                            {
                                return {slices, rows, columns};
                            }
                        }
                };

                /// @brief Asks how many sub-groups a work-group holds at most.
                struct max_num_sub_groups
                    : SushiSYCL::Api::NumberQuestion<max_num_sub_groups, std::uint32_t>
                {
                        static constexpr const char* K_QUERY = "max_num_sub_groups";
                };

                /// @brief Asks which sizes a sub-group may have.
                struct sub_group_sizes : SushiSYCL::Api::DeviceQuestion
                {
                        using return_type = std::vector<std::size_t>;

                        /// @brief Returns the answer of @p device.
                        static return_type read(SushiSYCL::Api::DeviceHandle device)
                        {
                            const std::vector<std::uint64_t> sizes =
                                SushiSYCL::Api::read_numbers(device, "sub_group_sizes");
                            return return_type(sizes.begin(), sizes.end());
                        }
                };

                /// @brief Asks for the size of a work-group's local memory, in bytes.
                struct local_mem_size
                    : SushiSYCL::Api::NumberQuestion<local_mem_size, std::uint64_t>
                {
                        static constexpr const char* K_QUERY = "local_mem_size";
                };

                /// @brief Asks for the step of the device's clock, in nanoseconds.
                struct profiling_timer_resolution
                    : SushiSYCL::Api::NumberQuestion<profiling_timer_resolution, std::size_t>
                {
                        static constexpr const char* K_QUERY = "profiling_timer_resolution";
                };

                /// @brief Asks whether the device and the host share one memory.
                struct host_unified_memory : SushiSYCL::Api::FlagQuestion<host_unified_memory>
                {
                        static constexpr const char* K_QUERY = "host_unified_memory";
                };
            } // namespace device
        } // namespace info
    } // namespace sushisycl_v0
} // namespace sycl
