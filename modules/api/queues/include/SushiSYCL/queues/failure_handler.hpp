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
#include <mutex>
#include <new>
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
    /**
     * @brief Hangs on a queue the handler that takes its failures, and keeps what its host tasks
     *        throw until then.
     *
     * What host tasks threw comes first, then one exception for each failure of a command. Any
     * thread may keep an exception.
     */
    class FailureHandler final
    {
        public:
            /// @brief Uses @p own, else the handler of @p context, else none.
            FailureHandler(sycl::context context, sycl::async_handler own)
                : context_(std::move(context)),
                  handler_(own ? std::move(own) : ContextAccess::handler_of(context_))
            {
            }

            FailureHandler(const FailureHandler&) = delete;
            FailureHandler& operator=(const FailureHandler&) = delete;
            FailureHandler(FailureHandler&&) = delete;
            FailureHandler& operator=(FailureHandler&&) = delete;

            /// @brief Logs the exceptions nobody asked for.
            ~FailureHandler()
            {
                log_all(thrown_);
            }

            /// @brief Returns the callbacks of @p handler, which `destroy` ends.
            [[nodiscard]] static QueueCallbacks callbacks_of(FailureHandler* handler) noexcept
            {
                return {handler, &FailureHandler::destroy, &FailureHandler::report,
                        &FailureHandler::keep};
            }

        private:
            /// @brief Destroys the handler @p data points to.
            static void destroy(void* data)
            {
                delete static_cast<FailureHandler*>(data);
            }

            /// @brief Calls the handler @p data points to with what it has kept and @p count failures,
            /// if there is any; without a handler the program ends then.
            static void report(void* data, const Status* failures, std::size_t count)
            {
                FailureHandler& self = *static_cast<FailureHandler*>(data);
                std::vector<std::exception_ptr> exceptions = self.take_thrown();
                if (exceptions.empty() && count == 0)
                {
                    return;
                }
                if (!self.handler_)
                {
                    log_all(exceptions);
                    end_after_failures(failures, count);
                }
                exceptions.reserve(exceptions.size() + count);
                for (std::size_t position = 0; position < count; ++position)
                {
                    exceptions.push_back(std::make_exception_ptr(sycl::exception(
                        self.context_, sycl::make_error_code(errc_of(failures[position])),
                        "a command failed: " + std::string(status_name(failures[position])))));
                }
                self.handler_(sycl::exception_list(std::move(exceptions)));
            }

            /// @brief Keeps @p exception in the handler @p data points to.
            static void keep(void* data, const std::exception_ptr& exception) noexcept
            {
                FailureHandler& self = *static_cast<FailureHandler*>(data);
                const std::scoped_lock lock(self.mutex_);
                try
                {
                    self.thrown_.push_back(exception);
                }
                catch (const std::bad_alloc&)
                {
                    log_lost_exception("there is no memory to keep it");
                }
            }

            /// @brief Returns what the host tasks have thrown since the last call.
            [[nodiscard]] std::vector<std::exception_ptr> take_thrown()
            {
                const std::scoped_lock lock(mutex_);
                return std::exchange(thrown_, {});
            }

            /// @brief Logs @p exceptions, which no handler gets.
            static void log_all(const std::vector<std::exception_ptr>& exceptions) noexcept
            {
                for (const std::exception_ptr& exception : exceptions)
                {
                    try
                    {
                        std::rethrow_exception(exception);
                    }
                    catch (const std::exception& error)
                    {
                        log_lost_exception(error.what());
                    }
                    catch (...)
                    {
                        log_lost_exception("it is no std::exception");
                    }
                }
            }

            sycl::context context_;
            sycl::async_handler handler_;
            std::mutex mutex_;
            std::vector<std::exception_ptr> thrown_;
    };
} // namespace SushiSYCL::Api
