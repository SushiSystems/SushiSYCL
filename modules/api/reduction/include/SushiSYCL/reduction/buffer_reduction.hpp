/**************************************************************************/
/* buffer_reduction.hpp                                                   */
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
 * @file buffer_reduction.hpp
 * @brief Makes reductions whose variable is the element of a buffer.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <SushiSYCL/buffers/access_kind.hpp>
#include <SushiSYCL/buffers/access_list.hpp>
#include <SushiSYCL/buffers/buffer.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/properties/property_list.hpp>
#include <SushiSYCL/reduction/reduction.hpp>
#include <SushiSYCL/reduction/reduction_properties.hpp>

namespace SushiSYCL::Api
{
    /// @brief Lets the command of @p group combine into the element of @p variable.
    /// @return The address of the element on the device.
    /// @throws sycl::exception with `errc::invalid` for another number of elements than one.
    template <typename T, typename AllocatorT>
    [[nodiscard]] T* reduction_variable(const sycl::buffer<T, 1, AllocatorT>& variable,
                                        AccessList& group, const sycl::property_list& properties)
    {
        if (variable.size() != 1)
        {
            throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                                  "a reduction needs a buffer with one element");
        }
        const bool starts_over =
            properties.has_property<sycl::property::reduction::initialize_to_identity>();
        AccessKind kind;
        kind.needs_data = !starts_over;
        kind.writes = true;
        return static_cast<T*>(group.add(BufferParts::part_of(variable), kind));
    }
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Combines what a kernel gives its reducer into the one element of @p vars.
        /// @param group Is the handler of the command.
        /// @throws exception with `errc::invalid` when @p vars has another number of elements, or
        /// when @p properties ask for an identity that is not known.
        template <typename T, typename AllocatorT, typename BinaryOperation>
        [[nodiscard]] auto reduction(buffer<T, 1, AllocatorT> vars,
                                     SushiSYCL::Api::AccessList& group, BinaryOperation combiner,
                                     const property_list& properties = {})
        {
            return reduction(SushiSYCL::Api::reduction_variable(vars, group, properties), combiner,
                             properties);
        }

        /// @brief Combines as above, where @p identity changes nothing under @p combiner.
        template <typename T, typename AllocatorT, typename BinaryOperation>
        [[nodiscard]] auto reduction(buffer<T, 1, AllocatorT> vars,
                                     SushiSYCL::Api::AccessList& group, const T& identity,
                                     BinaryOperation combiner, const property_list& properties = {})
        {
            return reduction(SushiSYCL::Api::reduction_variable(vars, group, properties), identity,
                             combiner, properties);
        }
    } // namespace sushisycl_v0
} // namespace sycl
