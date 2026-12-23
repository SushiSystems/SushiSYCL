/**************************************************************************/
/* queue_properties.hpp                                                   */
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
 * @file queue_properties.hpp
 * @brief Declares the properties of a queue.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/properties/property_list.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        class queue;

        namespace property
        {
            namespace queue
            {
                /// @brief Runs the commands of the queue one after the other.
                class in_order
                {
                };

                /// @brief Lets the events of the queue answer when their commands ran.
                class enable_profiling
                {
                };
            } // namespace queue
        } // namespace property

        template <>
        struct is_property<property::queue::in_order> : std::true_type
        {
        };

        template <>
        struct is_property_of<property::queue::in_order, queue> : std::true_type
        {
        };

        template <>
        struct is_property<property::queue::enable_profiling> : std::true_type
        {
        };

        template <>
        struct is_property_of<property::queue::enable_profiling, queue> : std::true_type
        {
        };
    } // namespace sushisycl_v0
} // namespace sycl
