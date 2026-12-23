/**************************************************************************/
/* data_destination.hpp                                                   */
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
 * @file data_destination.hpp
 * @brief Names the places where the data of a buffer may go at its end.
 * @author Mustafa Garip
 * @see modules/api/buffers/README.md
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <memory>

#include <SushiSYCL/buffer_requests/final_data_callbacks.hpp>

namespace SushiSYCL::Api
{
    /// @brief Is the host's copy itself, which belongs to the program.
    struct OwnCopyDestination
    {
            /// @brief Returns true: the program looks at the memory again.
            [[nodiscard]] bool is_wanted() const noexcept
            {
                return true;
            }

            /// @brief Does nothing, as the data is there.
            void write(const void* /*contents*/) const noexcept
            {
            }
    };

    /// @brief Is the host's copy itself, for as long as the program holds a `shared_ptr` to it.
    template <typename Element>
    struct SharedCopyDestination
    {
            std::weak_ptr<Element> memory; /**< Points to the copy, which the buffer shares. */

            /// @brief Returns whether anyone beside the buffer shares the memory.
            [[nodiscard]] bool is_wanted() const noexcept
            {
                return memory.use_count() > 1;
            }

            /// @brief Does nothing, as the data is there.
            void write(const void* /*contents*/) const noexcept
            {
            }
    };

    /// @brief Is where an output iterator points, for some elements of the buffer.
    template <typename Element, typename Iterator>
    struct IteratorDestination
    {
            Iterator first;    /**< Points to the first element written. */
            std::size_t begin; /**< Counts the bytes of the buffer before them. */
            std::size_t count; /**< Counts the elements. */

            /// @brief Returns true: the program promised that it is there.
            [[nodiscard]] bool is_wanted() const noexcept
            {
                return true;
            }

            /// @brief Copies the elements from @p contents, the buffer's first byte.
            void write(const void* contents) const noexcept
            {
                const auto* const bytes = static_cast<const std::byte*>(contents) + begin;
                std::copy_n(reinterpret_cast<const Element*>(bytes), count, first);
            }
    };

    /// @brief Is what a `weak_ptr` points to, as long as that exists.
    template <typename Element, typename Target>
    struct WeakDestination
    {
            std::weak_ptr<Target> memory; /**< Points to the first element written. */
            std::size_t begin;            /**< Counts the bytes of the buffer before them. */
            std::size_t count;            /**< Counts the elements. */

            /// @brief Returns whether the memory is still there.
            [[nodiscard]] bool is_wanted() const noexcept
            {
                return !memory.expired();
            }

            /// @brief Copies the elements from @p contents, unless the memory is gone by now.
            void write(const void* contents) const noexcept
            {
                if (const std::shared_ptr<Target> held = memory.lock())
                {
                    IteratorDestination<Element, std::remove_extent_t<Target>*>{held.get(), begin,
                                                                                count}
                        .write(contents);
                }
            }
    };

    /// @brief Returns the callbacks of a copy of @p destination.
    template <typename Destination>
    [[nodiscard]] FinalDataCallbacks final_data_to(const Destination& destination)
    {
        return {new Destination(destination),
                [](const void* data) noexcept
                {
                    return static_cast<const Destination*>(data)->is_wanted();
                },
                [](void* data, const void* contents) noexcept
                {
                    static_cast<const Destination*>(data)->write(contents);
                },
                [](void* data) noexcept
                {
                    delete static_cast<Destination*>(data);
                }};
    }
} // namespace SushiSYCL::Api
