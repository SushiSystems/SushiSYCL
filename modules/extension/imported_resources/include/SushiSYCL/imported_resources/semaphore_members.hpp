/**************************************************************************/
/* semaphore_members.hpp                                                  */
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
 * @file semaphore_members.hpp
 * @brief Defines the members of a queue and a handler for semaphores of another interface.
 * @author Mustafa Garip
 * @see modules/extension/imported_resources/README.md
 */

#pragma once

#include <cstdint>
#include <vector>

#include <SushiSYCL/events/event.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/imported_resources/external_semaphore.hpp>
#include <SushiSYCL/imported_resources/external_semaphore_handle_type.hpp>
#include <SushiSYCL/queues/handler.hpp>
#include <SushiSYCL/queues/queue.hpp>
#include <SushiSYCL/queues/queue_access.hpp>

namespace SushiSYCL::Api
{
    /// @brief Returns the use of @p semaphore, which does not count.
    /// @throws sycl::exception with `errc::invalid` for one that counts.
    [[nodiscard]] inline SemaphoreUse
    use_of(SemaphoreAction action, sycl::ext::oneapi::experimental::external_semaphore semaphore)
    {
        if (counts(semaphore.handle_type))
        {
            throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                                  "a semaphore that counts is used with a value");
        }
        return {action, semaphore.raw_handle, 0};
    }

    /// @brief Returns the use of @p value of @p semaphore, which counts.
    /// @throws sycl::exception with `errc::invalid` for one that does not.
    [[nodiscard]] inline SemaphoreUse
    use_of(SemaphoreAction action, sycl::ext::oneapi::experimental::external_semaphore semaphore,
           std::uint64_t value)
    {
        if (!counts(semaphore.handle_type))
        {
            throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                                  "a binary semaphore is used without a value");
        }
        return {action, semaphore.raw_handle, value};
    }
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        inline void handler::ext_oneapi_wait_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore)
        {
            keep_semaphore(
                SushiSYCL::Api::use_of(SushiSYCL::Api::SemaphoreAction::Wait, semaphore));
        }

        inline void handler::ext_oneapi_wait_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value)
        {
            keep_semaphore(
                SushiSYCL::Api::use_of(SushiSYCL::Api::SemaphoreAction::Wait, semaphore, value));
        }

        inline void handler::ext_oneapi_signal_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore)
        {
            keep_semaphore(
                SushiSYCL::Api::use_of(SushiSYCL::Api::SemaphoreAction::Signal, semaphore));
        }

        inline void handler::ext_oneapi_signal_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value)
        {
            keep_semaphore(
                SushiSYCL::Api::use_of(SushiSYCL::Api::SemaphoreAction::Signal, semaphore, value));
        }

        inline event queue::ext_oneapi_wait_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore)
        {
            return submit(
                [semaphore](handler& group)
                {
                    group.ext_oneapi_wait_external_semaphore(semaphore);
                });
        }

        inline event queue::ext_oneapi_wait_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore, event earlier)
        {
            return submit(
                [semaphore, &earlier](handler& group)
                {
                    group.depends_on(earlier);
                    group.ext_oneapi_wait_external_semaphore(semaphore);
                });
        }

        inline event queue::ext_oneapi_wait_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore,
            const std::vector<event>& earlier)
        {
            return submit(
                [semaphore, &earlier](handler& group)
                {
                    group.depends_on(earlier);
                    group.ext_oneapi_wait_external_semaphore(semaphore);
                });
        }

        inline event queue::ext_oneapi_wait_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value)
        {
            return submit(
                [semaphore, value](handler& group)
                {
                    group.ext_oneapi_wait_external_semaphore(semaphore, value);
                });
        }

        inline event queue::ext_oneapi_wait_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value,
            event earlier)
        {
            return submit(
                [semaphore, value, &earlier](handler& group)
                {
                    group.depends_on(earlier);
                    group.ext_oneapi_wait_external_semaphore(semaphore, value);
                });
        }

        inline event queue::ext_oneapi_wait_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value,
            const std::vector<event>& earlier)
        {
            return submit(
                [semaphore, value, &earlier](handler& group)
                {
                    group.depends_on(earlier);
                    group.ext_oneapi_wait_external_semaphore(semaphore, value);
                });
        }

        inline event queue::ext_oneapi_signal_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore)
        {
            return submit(
                [semaphore](handler& group)
                {
                    group.ext_oneapi_signal_external_semaphore(semaphore);
                });
        }

        inline event queue::ext_oneapi_signal_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore, event earlier)
        {
            return submit(
                [semaphore, &earlier](handler& group)
                {
                    group.depends_on(earlier);
                    group.ext_oneapi_signal_external_semaphore(semaphore);
                });
        }

        inline event queue::ext_oneapi_signal_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore,
            const std::vector<event>& earlier)
        {
            return submit(
                [semaphore, &earlier](handler& group)
                {
                    group.depends_on(earlier);
                    group.ext_oneapi_signal_external_semaphore(semaphore);
                });
        }

        inline event queue::ext_oneapi_signal_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value)
        {
            return submit(
                [semaphore, value](handler& group)
                {
                    group.ext_oneapi_signal_external_semaphore(semaphore, value);
                });
        }

        inline event queue::ext_oneapi_signal_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value,
            event earlier)
        {
            return submit(
                [semaphore, value, &earlier](handler& group)
                {
                    group.depends_on(earlier);
                    group.ext_oneapi_signal_external_semaphore(semaphore, value);
                });
        }

        inline event queue::ext_oneapi_signal_external_semaphore(
            ext::oneapi::experimental::external_semaphore semaphore, std::uint64_t value,
            const std::vector<event>& earlier)
        {
            return submit(
                [semaphore, value, &earlier](handler& group)
                {
                    group.depends_on(earlier);
                    group.ext_oneapi_signal_external_semaphore(semaphore, value);
                });
        }
    } // namespace sushisycl_v0
} // namespace sycl
