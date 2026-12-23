/**************************************************************************/
/* owned_request.hpp                                                      */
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
 * @file owned_request.hpp
 * @brief Owns the callbacks of a request until a buffer has them.
 * @author Mustafa Garip
 * @see modules/api/buffers/README.md
 */

#pragma once

#include <SushiSYCL/buffer_requests/buffer_request.hpp>

namespace SushiSYCL::Api
{
    /// @brief Holds a request and destroys its callbacks unless a buffer has taken them over.
    class OwnedRequest final
    {
        public:
            OwnedRequest() noexcept = default;
            OwnedRequest(const OwnedRequest&) = delete;
            OwnedRequest& operator=(const OwnedRequest&) = delete;
            OwnedRequest(OwnedRequest&&) = delete;
            OwnedRequest& operator=(OwnedRequest&&) = delete;

            ~OwnedRequest()
            {
                if (request_.host_memory.destroy != nullptr)
                {
                    request_.host_memory.destroy(request_.host_memory.data);
                }
                if (request_.final_data.destroy != nullptr)
                {
                    request_.final_data.destroy(request_.final_data.data);
                }
            }

            /// @brief Returns the request.
            [[nodiscard]] BufferRequest& operator*() noexcept
            {
                return request_;
            }

            /// @brief Returns the request.
            [[nodiscard]] BufferRequest* operator->() noexcept
            {
                return &request_;
            }

            /// @brief Leaves the callbacks to the buffer that was made.
            void release() noexcept
            {
                request_ = {};
            }

        private:
            BufferRequest request_;
    };
} // namespace SushiSYCL::Api
