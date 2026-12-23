/**************************************************************************/
/* host_memory.hpp                                                        */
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
 * @file host_memory.hpp
 * @brief Allocates the host's copy of a buffer with the program's allocator.
 * @author Mustafa Garip
 * @see modules/api/buffers/README.md
 */

#pragma once

#include <cstddef>
#include <memory>

#include <SushiSYCL/buffer_requests/host_memory_callbacks.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Owns the elements @p Allocator allocates for the host's copy of a buffer.
     *
     * @tparam Allocator An allocator with pointers that are plain addresses.
     */
    template <typename Allocator>
    class HostMemory final
    {
            using Traits = std::allocator_traits<Allocator>;

        public:
            using Element = typename Traits::value_type;

            /// @brief Allocates nothing yet, and @p count elements later.
            HostMemory(const Allocator& allocator, std::size_t count)
                : allocator_(allocator), count_(count)
            {
            }

            HostMemory(const HostMemory&) = delete;
            HostMemory& operator=(const HostMemory&) = delete;
            HostMemory(HostMemory&&) = delete;
            HostMemory& operator=(HostMemory&&) = delete;

            ~HostMemory()
            {
                if (memory_ != nullptr)
                {
                    Traits::deallocate(allocator_, memory_, count_);
                }
            }

            /// @brief Allocates the elements and returns the first one.
            /// @pre It has not been called.
            Element* allocate()
            {
                memory_ = Traits::allocate(allocator_, count_);
                return memory_;
            }

            /// @brief Returns the callbacks for @p memory, which they destroy.
            [[nodiscard]] static HostMemoryCallbacks
            callbacks_of(std::unique_ptr<HostMemory> memory) noexcept
            {
                return {memory.release(),
                        [](void* data, void*& elements) noexcept
                        {
                            return static_cast<HostMemory*>(data)->try_allocate(elements);
                        },
                        [](void* data) noexcept
                        {
                            delete static_cast<HostMemory*>(data);
                        }};
            }

        private:
            /// @brief Allocates the elements and returns whether the allocator threw nothing.
            Status try_allocate(void*& elements) noexcept
            {
                try
                {
                    elements = allocate();
                    return Status::Ok;
                }
                catch (...)
                {
                    return Status::OutOfHostMemory;
                }
            }

            Allocator allocator_;
            std::size_t count_;
            Element* memory_ = nullptr;
    };

    /// @brief Keeps an object that owns the host's copy of a buffer, such as a `shared_ptr`.
    template <typename Owner>
    [[nodiscard]] HostMemoryCallbacks kept_host_memory(const Owner& owner)
    {
        return {new Owner(owner), nullptr, [](void* data) noexcept
                {
                    delete static_cast<Owner*>(data);
                }};
    }
} // namespace SushiSYCL::Api
