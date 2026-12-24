/**************************************************************************/
/* external_semaphore_functions.hpp                                       */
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
 * @file external_semaphore_functions.hpp
 * @brief Declares the functions that import semaphores of another interface.
 * @author Mustafa Garip
 * @see modules/extension/imported_resources/README.md
 */

#pragma once

#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/imported_resources/external_semaphore.hpp>
#include <SushiSYCL/imported_resources/external_semaphore_descriptor.hpp>
#include <SushiSYCL/imported_resources/resource_access.hpp>
#include <SushiSYCL/imported_resources/resource_device.hpp>
#include <SushiSYCL/imported_resources/resource_request.hpp>
#include <SushiSYCL/queues/queue.hpp>

/// @brief Says that queues can take turns with another interface through its semaphores.
#define SUSHISYCL_EXT_EXTERNAL_SEMAPHORE 1

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /**
             * @brief Imports the semaphore @p description names for @p importer.
             *
             * The handle changes its owner as that of memory does.
             * @throws sycl::exception with `errc::feature_not_supported` for a handle type the
             *         device does not take.
             */
            template <typename ResourceType>
            [[nodiscard]] external_semaphore
            import_external_semaphore(external_semaphore_descriptor<ResourceType> description,
                                      const device& importer, const context& owner)
            {
                external_semaphore semaphore;
                semaphore.handle_type = description.handle_type;
                SushiSYCL::Api::require(
                    SushiSYCL::Api::import_semaphore(
                        SushiSYCL::Api::resource_device(importer, owner),
                        SushiSYCL::Api::request_of(description.external_resource,
                                                   description.handle_type),
                        semaphore.raw_handle),
                    "the import of a semaphore");
                return semaphore;
            }

            /// @brief Imports a semaphore for the device of @p importer.
            template <typename ResourceType>
            [[nodiscard]] external_semaphore
            import_external_semaphore(external_semaphore_descriptor<ResourceType> description,
                                      const queue& importer)
            {
                return import_external_semaphore(description, importer.get_device(),
                                                 importer.get_context());
            }

            /// @brief Gives @p semaphore back, which no command uses any more.
            inline void release_external_semaphore(external_semaphore semaphore,
                                                   const device& importer, const context& owner)
            {
                SushiSYCL::Api::require(
                    SushiSYCL::Api::release_semaphore(
                        SushiSYCL::Api::resource_device(importer, owner), semaphore.raw_handle),
                    "the release of a semaphore");
            }

            /// @brief Gives back a semaphore of the device of @p importer.
            inline void release_external_semaphore(external_semaphore semaphore,
                                                   const queue& importer)
            {
                release_external_semaphore(semaphore, importer.get_device(),
                                           importer.get_context());
            }
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
