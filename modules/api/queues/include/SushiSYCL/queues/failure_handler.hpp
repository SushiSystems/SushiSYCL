/**************************************************************************/
/* failure_handler.hpp                                                    */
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
 * @file failure_handler.hpp
 * @brief Hands the failures of a queue to the handler of the program.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <cstddef>
#include <exception>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <SushiSYCL/devices/context.hpp>
#include <SushiSYCL/devices/context_access.hpp>
#include <SushiSYCL/event_tickets/queue_callbacks.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/exception_list.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/queues/queue_access.hpp>
#include <SushiSYCL/status/status_name.hpp>

namespace SushiSYCL::Api
{
    /// @brief Hangs on a queue the handler that takes its failures.
    class FailureHandler final
    {
        public:
            /// @brief Uses @p own, else the handler of @p context, else none.
            FailureHandler(sycl::context context, sycl::async_handler own)
                : context_(std::move(context)),
                  handler_(own ? std::move(own) : ContextAccess::handler_of(context_))
            {
            }

            /// @brief Returns the callbacks of @p handler, which `destroy` ends.
            [[nodiscard]] static QueueCallbacks callbacks_of(FailureHandler* handler) noexcept
            {
                return {handler, &FailureHandler::destroy, &FailureHandler::report};
            }

        private:
            /// @brief Destroys the handler @p data points to.
            static void destroy(void* data)
            {
                delete static_cast<FailureHandler*>(data);
            }

            /// @brief Calls the handler @p data points to with @p count failures; without one the
            /// program ends.
            static void report(void* data, const Status* failures, std::size_t count)
            {
                const FailureHandler& self = *static_cast<const FailureHandler*>(data);
                if (!self.handler_)
                {
                    end_after_failures(failures, count);
                }
                std::vector<std::exception_ptr> exceptions;
                exceptions.reserve(count);
                for (std::size_t position = 0; position < count; ++position)
                {
                    exceptions.push_back(std::make_exception_ptr(sycl::exception(
                        self.context_, sycl::make_error_code(errc_of(failures[position])),
                        "a command failed: " + std::string(status_name(failures[position])))));
                }
                self.handler_(sycl::exception_list(std::move(exceptions)));
            }

            sycl::context context_;
            sycl::async_handler handler_;
    };
} // namespace SushiSYCL::Api
