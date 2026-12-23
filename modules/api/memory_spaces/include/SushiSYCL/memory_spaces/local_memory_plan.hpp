/**************************************************************************/
/* local_memory_plan.hpp                                                  */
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
 * @file local_memory_plan.hpp
 * @brief Declares how the accessors of a command share the local memory of a work-group.
 * @author Mustafa Garip
 * @see modules/api/memory_spaces/README.md
 */

#pragma once

#include <cstddef>

namespace SushiSYCL::Api
{
    /// @brief Gives each accessor of a command its place in the local memory of a work-group.
    class LocalMemoryPlan final
    {
        public:
            /**
             * @brief Adds @p size bytes behind those given so far.
             *
             * @param alignment A power of two.
             * @return Where they start, in bytes from the start of the memory.
             */
            [[nodiscard]] constexpr std::size_t reserve(std::size_t size,
                                                        std::size_t alignment) noexcept
            {
                const std::size_t start = (size_ + alignment - 1) / alignment * alignment;
                size_ = start + size;
                return start;
            }

            /// @brief Returns how many bytes a work-group needs.
            [[nodiscard]] constexpr std::size_t size() const noexcept
            {
                return size_;
            }

        private:
            std::size_t size_ = 0;
    };
} // namespace SushiSYCL::Api
