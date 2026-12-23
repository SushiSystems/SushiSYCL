/**************************************************************************/
/* access_list.hpp                                                        */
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
 * @file access_list.hpp
 * @brief Collects the buffers a command uses.
 * @author Mustafa Garip
 * @see modules/api/buffers/README.md
 */

#pragma once

#include <cstddef>
#include <cstring>
#include <vector>

#include <SushiSYCL/buffer_requests/buffer_access.hpp>
#include <SushiSYCL/buffers/access_kind.hpp>
#include <SushiSYCL/buffers/buffer_part.hpp>
#include <SushiSYCL/buffers/buffer_share.hpp>
#include <SushiSYCL/buffers/shared_buffer_access.hpp>
#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/exceptions/failure.hpp>

namespace SushiSYCL::Api
{
    /// @brief Collects what a command does with buffers, and finds their memory on its device.
    class AccessList final
    {
        public:
            /// @brief Is empty, for a command of @p queue, whose device is @p device.
            AccessList(SharedQueue& queue, const sycl::device& device) noexcept
                : queue_(queue), device_(device)
            {
            }

            /**
             * @brief Adds an access to @p part.
             *
             * @return The address at which the command finds the first byte of the part.
             * @throws sycl::exception with `errc::invalid` for a buffer that is bound to a context
             *         without the device, and with `errc::memory_allocation`.
             */
            void* add(const BufferPart& part, const AccessKind& kind)
            {
                if (!part.allows(device_))
                {
                    throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                                          "the buffer is bound to a context without the device of "
                                          "the queue");
                }
                void* const memory = place(part.buffer(), kind.is_on_host);
                shares_.emplace_back(part.buffer());
                accesses_.push_back({&part.buffer(), part.begin(), part.size(), kind.is_on_host,
                                     kind.needs_data, kind.writes});
                addresses_.push_back(static_cast<std::byte*>(memory) + part.begin());
                return addresses_.back();
            }

            /// @brief Adds an access to the part @p stand_in stands for, whose address the launch
            /// puts in the place of the stand-in's.
            void add(const StandIn& stand_in, const AccessKind& kind)
            {
                void* const address = add(*stand_in.part, kind);
                places_.push_back({&stand_in, address});
            }

            /// @brief Returns the address for @p stand_in.
            /// @throws sycl::exception with `errc::kernel_argument` when nobody has added it.
            [[nodiscard]] void* address_of(const StandIn& stand_in) const
            {
                for (const Place& place : places_)
                {
                    if (place.stand_in == &stand_in)
                    {
                        return place.address;
                    }
                }
                throw sycl::exception(sycl::make_error_code(sycl::errc::kernel_argument),
                                      "the command uses a placeholder accessor it did not require");
            }

            /// @brief Turns the access that found its part at @p address into a read on the host.
            void move_to_host(const void* address)
            {
                for (std::size_t index = 0; index < accesses_.size(); ++index)
                {
                    if (addresses_[index] == address)
                    {
                        static_cast<void>(place(*accesses_[index].buffer, true));
                        accesses_[index].is_on_host = true;
                        accesses_[index].needs_data = true;
                        accesses_[index].writes = false;
                    }
                }
            }

            /**
             * @brief Replaces the stand-ins in the @p size bytes of @p object with their addresses.
             *
             * An accessor without a device holds the address of its stand-in twice in a row, and the
             * first of the two is replaced.
             */
            void replace_stand_ins(void* object, std::size_t size) const noexcept
            {
                auto* const bytes = static_cast<unsigned char*>(object);
                const void* pair[2] = {};
                for (std::size_t offset = 0; !places_.empty() && offset + sizeof(pair) <= size;
                     offset += alignof(void*))
                {
                    std::memcpy(pair, bytes + offset, sizeof(pair));
                    for (const Place& place : places_)
                    {
                        if (pair[0] == place.stand_in && pair[1] == place.stand_in)
                        {
                            std::memcpy(bytes + offset, &place.address, sizeof(place.address));
                        }
                    }
                }
            }

            /// @brief Returns the accesses, valid until the next one is added.
            [[nodiscard]] const std::vector<BufferAccess>& accesses() const noexcept
            {
                return accesses_;
            }

        private:
            /// @brief Joins a stand-in with the address it stands for.
            struct Place
            {
                    const StandIn* stand_in; /**< Points to the stand-in. */
                    void* address;           /**< Is the address on the device. */
            };

            /// @brief Returns where the command finds the first byte of @p buffer.
            [[nodiscard]] void* place(SharedBuffer& buffer, bool is_on_host) const
            {
                void* memory = nullptr;
                require(place_buffer(queue_, buffer, is_on_host, memory), "an accessor");
                return memory;
            }

            SharedQueue& queue_;
            const sycl::device& device_;
            std::vector<BufferAccess> accesses_;
            // For each access, the address of its part and a share of its buffer.
            std::vector<void*> addresses_;
            std::vector<BufferShare> shares_;
            std::vector<Place> places_;
    };
} // namespace SushiSYCL::Api
