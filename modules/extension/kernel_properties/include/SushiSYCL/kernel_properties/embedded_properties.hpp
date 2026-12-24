/**************************************************************************/
/* embedded_properties.hpp                                                */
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
 * @file embedded_properties.hpp
 * @brief Declares properties_tag and reads the properties a kernel type gives for it.
 * @author Mustafa Garip
 * @see modules/extension/kernel_properties/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/commands/declared_value.hpp>
#include <SushiSYCL/commands/device_needs.hpp>
#include <SushiSYCL/commands/group_needs.hpp>
#include <SushiSYCL/commands/kernel_needs.hpp>
#include <SushiSYCL/property_lists/properties.hpp>
#include <SushiSYCL/property_lists/sorted_values.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Asks a kernel for its properties: `auto get(properties_tag) const`.
            struct properties_tag
            {
            };
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Extension
{
    /// @brief Holds what the properties of a list together ask of a launch.
    template <typename Properties>
    struct NeedsOfProperties;

    /// @brief Lets every property add its part.
    template <typename... Values>
    struct NeedsOfProperties<sycl::ext::oneapi::experimental::properties<SortedValues<Values...>>>
    {
        private:
            /// @brief Holds both parts while the properties fill them.
            struct Needs
            {
                    GroupNeeds groups;  /**< Says which work-groups the kernel takes. */
                    DeviceNeeds device; /**< Says which devices it takes. */
            };

            /// @brief Returns what @p Values ask for.
            static constexpr Needs collect() noexcept
            {
                Needs needs;
                (Values::ask(needs.groups, needs.device), ...);
                return needs;
            }

        public:
            /// @brief Says which work-groups the kernel takes.
            static constexpr GroupNeeds K_GROUPS = collect().groups;

            /// @brief Says which devices the kernel takes.
            static constexpr DeviceNeeds K_DEVICE = collect().device;

            static_assert(K_GROUPS.dimensions >= 0,
                          "The properties of a kernel size its work-groups in one number of "
                          "dimensions.");
    };
} // namespace SushiSYCL::Extension

namespace SushiSYCL
{
    /// @brief Reads what a kernel with `get(properties_tag)` asks for.
    template <typename Kernel>
    struct KernelNeeds<Kernel, std::void_t<decltype(declared_value<const Kernel&>().get(
                                   sycl::ext::oneapi::experimental::properties_tag{}))>>
        : Extension::NeedsOfProperties<std::decay_t<decltype(declared_value<const Kernel&>().get(
              sycl::ext::oneapi::experimental::properties_tag{}))>>
    {
    };
} // namespace SushiSYCL
