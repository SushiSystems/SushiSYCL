/**************************************************************************/
/* buffer_plan.hpp                                                        */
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
 * @file buffer_plan.hpp
 * @brief Makes the buffers for what the program gives them at the start.
 * @author Mustafa Garip
 * @see modules/api/buffers/README.md
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

#include <SushiSYCL/buffers/buffer_part.hpp>
#include <SushiSYCL/buffers/buffer_properties.hpp>
#include <SushiSYCL/buffers/data_destination.hpp>
#include <SushiSYCL/buffers/host_memory.hpp>
#include <SushiSYCL/buffers/host_mutex.hpp>
#include <SushiSYCL/buffers/owned_request.hpp>
#include <SushiSYCL/properties/property_list.hpp>

namespace SushiSYCL::Api
{
    /// @brief Makes buffers of some elements of the type @p Element.
    template <typename Element, typename Allocator>
    class BufferPlan final
    {
            using Memory = HostMemory<Allocator>;
            using Value = std::remove_const_t<Element>;

        public:
            using Part = std::shared_ptr<const BufferPart>;

            /// @brief Is for @p count elements, whose copy on the host @p allocator allocates; both
            /// it and @p properties outlive the plan.
            BufferPlan(std::size_t count, const Allocator& allocator,
                       const sycl::property_list& properties) noexcept
                : count_(count), allocator_(allocator), properties_(properties)
            {
            }

            /// @brief Makes a buffer whose elements hold nothing yet.
            [[nodiscard]] Part make() const
            {
                OwnedRequest request;
                request->host_memory =
                    Memory::callbacks_of(std::make_unique<Memory>(allocator_, count_));
                return finish(request);
            }

            /// @brief Makes a buffer that uses the elements from @p data on until its end, and
            /// leaves its data there unless they are `const`.
            template <typename Host>
            [[nodiscard]] Part make_over(Host* data) const
            {
                using KeepsPointer = sycl::property::buffer::use_host_ptr;
                OwnedRequest request;
                request->host_memory =
                    Memory::callbacks_of(std::make_unique<Memory>(allocator_, count_));
                request->is_memory_lent = true;
                if constexpr (!std::is_const_v<Host>)
                {
                    request->final_data = final_data_to(OwnCopyDestination{});
                }
                if (!std::is_const_v<Host> || properties_.has_property<KeepsPointer>())
                {
                    request->host_data = const_cast<Value*>(data);
                }
                else
                {
                    request->read_only = data;
                }
                return finish(request);
            }

            /// @brief Makes a buffer that shares the elements @p data points to, and leaves its data
            /// there when somebody else shares them at its end.
            template <typename Shared>
            [[nodiscard]] Part make_over(const std::shared_ptr<Shared>& data) const
            {
                OwnedRequest request;
                request->host_data = const_cast<Value*>(data.get());
                request->host_memory = kept_host_memory(data);
                request->final_data = final_data_to(SharedCopyDestination<Shared>{data});
                return finish(request);
            }

            /// @brief Makes a buffer with a copy of the elements from @p first on.
            template <typename Iterator>
            [[nodiscard]] Part make_from(Iterator first) const
            {
                auto memory = std::make_unique<Memory>(allocator_, count_);
                Value* const elements = memory->allocate();
                std::copy_n(first, count_, elements);
                OwnedRequest request;
                request->host_data = elements;
                request->host_memory = Memory::callbacks_of(std::move(memory));
                return finish(request);
            }

        private:
            /// @brief Makes the buffer of @p request, which has everything but the size.
            [[nodiscard]] Part finish(OwnedRequest& request) const
            {
                request->size = count_ * sizeof(Element);
                request->alignment = alignof(Element);
                using UsesMutex = sycl::property::buffer::use_mutex;
                if (properties_.has_property<UsesMutex>())
                {
                    request->host_mutex = host_mutex_callbacks(
                        *properties_.get_property<UsesMutex>().get_mutex_ptr());
                }
                Part part = std::make_shared<const BufferPart>(*request, properties_);
                request.release();
                return part;
            }

            std::size_t count_;
            const Allocator& allocator_;
            const sycl::property_list& properties_;
    };
} // namespace SushiSYCL::Api
