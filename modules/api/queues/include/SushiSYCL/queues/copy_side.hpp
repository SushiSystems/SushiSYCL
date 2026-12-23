/**************************************************************************/
/* copy_side.hpp                                                          */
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
 * @file copy_side.hpp
 * @brief Says where the bytes of one side of a copy are.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <cstddef>
#include <memory>
#include <type_traits>

#include <SushiSYCL/access_modes/access_mode.hpp>
#include <SushiSYCL/access_modes/access_target.hpp>
#include <SushiSYCL/accessors/accessor.hpp>
#include <SushiSYCL/accessors/accessor_parts.hpp>
#include <SushiSYCL/buffers/access_list.hpp>
#include <SushiSYCL/queues/byte_rows.hpp>
#include <SushiSYCL/queues/queue_commands.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Finds the bytes of what a copy reads or writes; each kind of side is a case of it.
     *
     * A case says whether a copy may read and write there, returns the first byte and the rows of a
     * side in a copy of a size, and holds the side until the copy has ended.
     */
    template <typename Side>
    struct CopySide;

    /// @brief Is the case of bytes side by side the program keeps alive.
    template <typename Element>
    struct CopySide<Element*>
    {
            static constexpr bool K_CAN_READ = true;
            static constexpr bool K_CAN_WRITE = !std::is_const_v<Element>;

            /// @brief Returns the address @p side.
            [[nodiscard]] static Element* first(const AccessList& /*list*/, Element* side) noexcept
            {
                return side;
            }

            /// @brief Returns one row of @p size bytes.
            [[nodiscard]] static ByteRows rows(Element* /*side*/, std::size_t size) noexcept
            {
                return single_row(size);
            }

            /// @brief Does nothing.
            static void hold(QueueCommands& /*queue*/, Element* /*side*/) noexcept
            {
            }
    };

    /// @brief Is the case of bytes side by side the copy keeps alive too.
    template <typename Element>
    struct CopySide<std::shared_ptr<Element>>
    {
            static constexpr bool K_CAN_READ = true;
            static constexpr bool K_CAN_WRITE = !std::is_const_v<Element>;

            /// @brief Returns the address @p side points to.
            [[nodiscard]] static auto first(const AccessList& /*list*/,
                                            const std::shared_ptr<Element>& side) noexcept
            {
                return side.get();
            }

            /// @brief Returns one row of @p size bytes.
            [[nodiscard]] static ByteRows rows(const std::shared_ptr<Element>& /*side*/,
                                               std::size_t size) noexcept
            {
                return single_row(size);
            }

            /// @brief Shares @p side until the command of @p queue has ended.
            static void hold(QueueCommands& queue, const std::shared_ptr<Element>& side)
            {
                queue.keep_until_end(side);
            }
    };

    /// @brief Is the case of the elements an accessor reaches.
    template <typename Data, int Dimensions, sycl::access_mode Mode, sycl::target Target,
              sycl::access::placeholder Holder>
    struct CopySide<sycl::accessor<Data, Dimensions, Mode, Target, Holder>>
    {
            using Side = sycl::accessor<Data, Dimensions, Mode, Target, Holder>;

            static constexpr bool K_CAN_READ = is_reading_mode_v<Mode>;
            static constexpr bool K_CAN_WRITE = is_writing_mode_v<Mode>;

            /// @brief Returns where the command of @p list finds the first element of @p side.
            [[nodiscard]] static auto first(const AccessList& list, const Side& side)
            {
                return AccessorParts::first_in(list, side);
            }

            /// @brief Returns the rows of @p side.
            [[nodiscard]] static ByteRows rows(const Side& side, std::size_t /*size*/) noexcept
            {
                return byte_rows_of(AccessorParts::shape_of(side), AccessorParts::extent_of(side),
                                    sizeof(Data));
            }

            /// @brief Does nothing, as the accessor holds its buffer.
            static void hold(QueueCommands& /*queue*/, const Side& /*side*/) noexcept
            {
            }
    };
} // namespace SushiSYCL::Api
