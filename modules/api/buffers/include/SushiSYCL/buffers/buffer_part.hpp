/**************************************************************************/
/* buffer_part.hpp                                                        */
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
 * @file buffer_part.hpp
 * @brief Names the bytes a sycl::buffer stands for.
 * @author Mustafa Garip
 * @see modules/api/buffers/README.md
 */

#pragma once

#include <cstddef>
#include <memory>

#include <SushiSYCL/buffers/buffer_owner.hpp>
#include <SushiSYCL/buffers/buffer_properties.hpp>
#include <SushiSYCL/devices/context_access.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/properties/property_list.hpp>

namespace SushiSYCL::Api
{
    class BufferPart;

    /// @brief Stands for the memory of a part in an accessor that has no device yet; the launch
    /// replaces its address.
    struct StandIn
    {
            const BufferPart* part = nullptr; /**< Points to the part. */
            bool discards = false; /**< Says whether the accessor needs no earlier data. */
    };

    /// @brief Names a whole buffer or a part of one, and shares its owner.
    class BufferPart final
    {
        public:
            /// @brief Makes the buffer @p request describes and names all of it.
            BufferPart(const BufferRequest& request, const sycl::property_list& properties)
                : size_(request.size),
                  properties_(properties),
                  owner_(std::make_shared<const BufferOwner>(request))
            {
            }

            /// @brief Names @p size bytes behind the first @p begin bytes of @p whole.
            BufferPart(const BufferPart& whole, std::size_t begin, std::size_t size)
                : begin_(begin),
                  size_(size),
                  is_sub_buffer_(true),
                  properties_(whole.properties_),
                  owner_(whole.owner_)
            {
            }

            BufferPart(const BufferPart&) = delete;
            BufferPart& operator=(const BufferPart&) = delete;
            BufferPart(BufferPart&&) = delete;
            BufferPart& operator=(BufferPart&&) = delete;
            ~BufferPart() = default;

            /// @brief Returns the buffer of the library.
            [[nodiscard]] SharedBuffer& buffer() const noexcept
            {
                return owner_->get();
            }

            /// @brief Returns how many bytes of the buffer come before the part.
            [[nodiscard]] std::size_t begin() const noexcept
            {
                return begin_;
            }

            /// @brief Returns how many bytes the part has.
            [[nodiscard]] std::size_t size() const noexcept
            {
                return size_;
            }

            /// @brief Returns whether it was made as a part of a buffer.
            [[nodiscard]] bool is_sub_buffer() const noexcept
            {
                return is_sub_buffer_;
            }

            /// @brief Returns the properties of the buffer.
            [[nodiscard]] const sycl::property_list& properties() const noexcept
            {
                return properties_;
            }

            /// @brief Returns whether commands on @p device may use the buffer.
            [[nodiscard]] bool allows(const sycl::device& device) const
            {
                using Bound = sycl::property::buffer::context_bound;
                return !properties_.has_property<Bound>() ||
                       ContextAccess::holds(properties_.get_property<Bound>().get_context(),
                                            device);
            }

            /// @brief Returns what stands for the part, valid as long as the part.
            [[nodiscard]] const StandIn& stand_in(bool discards) const noexcept
            {
                return stand_ins_[discards ? 1 : 0];
            }

        private:
            std::size_t begin_ = 0;
            std::size_t size_;
            bool is_sub_buffer_ = false;
            StandIn stand_ins_[2] = {{this, false}, {this, true}};
            sycl::property_list properties_;
            // It takes callbacks over, so nothing after it may fail.
            std::shared_ptr<const BufferOwner> owner_;
    };
} // namespace SushiSYCL::Api
