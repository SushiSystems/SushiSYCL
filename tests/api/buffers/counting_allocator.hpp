/**************************************************************************/
/* counting_allocator.hpp                                                 */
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
 * @file counting_allocator.hpp
 * @brief Counts what a buffer allocates on the host.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#pragma once

#include <cstddef>
#include <memory>

/// @brief Counts the elements allocated and freed.
struct AllocationCounts
{
        std::size_t allocated = 0; /**< Counts the elements allocated. */
        std::size_t freed = 0;     /**< Counts the elements freed. */
};

/// @brief Allocates as `std::allocator` does and counts in an object it does not own.
template <typename Element>
class CountingAllocator
{
    public:
        using value_type = Element;

        /// @brief Counts in @p counts.
        explicit CountingAllocator(AllocationCounts& counts) noexcept : counts_(&counts)
        {
        }

        /// @brief Counts where @p other does.
        template <typename Other>
        CountingAllocator(const CountingAllocator<Other>& other) noexcept : counts_(other.counts())
        {
        }

        /// @brief Allocates @p count elements.
        Element* allocate(std::size_t count)
        {
            counts_->allocated += count;
            return std::allocator<Element>().allocate(count);
        }

        /// @brief Frees @p count elements from @p elements on.
        void deallocate(Element* elements, std::size_t count) noexcept
        {
            counts_->freed += count;
            std::allocator<Element>().deallocate(elements, count);
        }

        /// @brief Returns where it counts.
        AllocationCounts* counts() const noexcept
        {
            return counts_;
        }

        friend bool operator==(const CountingAllocator& left,
                               const CountingAllocator& right) noexcept
        {
            return left.counts_ == right.counts_;
        }

    private:
        AllocationCounts* counts_;
};
