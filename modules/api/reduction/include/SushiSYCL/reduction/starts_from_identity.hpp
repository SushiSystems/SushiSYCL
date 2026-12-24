/**************************************************************************/
/* starts_from_identity.hpp                                               */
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
 * @file starts_from_identity.hpp
 * @brief Declares what tells whether a reduction leaves out what its variables hold.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/properties/property_list.hpp>
#include <SushiSYCL/reduction/reduction_properties.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Returns whether @p properties ask a reduction to start from its identity.
     *
     * @tparam Identity `KnownIdentity`, `GivenIdentity` or `NoIdentity`.
     * @throws sycl::exception with `errc::invalid` when they do and there is none.
     */
    template <typename Identity>
    [[nodiscard]] bool starts_from_identity(const sycl::property_list& properties)
    {
        const bool starts_over =
            properties.has_property<sycl::property::reduction::initialize_to_identity>();
        if (starts_over && !Identity::K_HAS_VALUE)
        {
            throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                                  "a reduction starts from an identity, and nobody knows that of "
                                  "its operator");
        }
        return starts_over;
    }
} // namespace SushiSYCL::Api
