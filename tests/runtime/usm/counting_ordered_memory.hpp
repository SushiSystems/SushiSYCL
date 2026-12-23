/**************************************************************************/
/* counting_ordered_memory.hpp                                            */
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
 * @file counting_ordered_memory.hpp
 * @brief Holds ordered memory that only counts its allocations.
 * @author Mustafa Garip
 * @see tests/runtime/usm/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/usm/ordered_memory.hpp>

/// @brief Hands out one byte as every allocation and counts how many are alive.
class CountingOrderedMemory final : public SushiSYCL::Runtime::OrderedMemoryCapability
{
    public:
        SushiSYCL::Result<void*> allocate(SushiSYCL::Runtime::Stream& /*stream*/,
                                          std::size_t /*size*/, std::size_t /*alignment*/) override
        {
            ++live_;
            return static_cast<void*>(&byte_);
        }

        SushiSYCL::Status release(SushiSYCL::Runtime::Stream& /*stream*/,
                                  void* /*pointer*/) override
        {
            --live_;
            return SushiSYCL::Status::Ok;
        }

        /// @brief Returns the count of the allocations not released yet.
        [[nodiscard]] int live() const
        {
            return live_;
        }

    private:
        std::byte byte_{};
        int live_ = 0;
};
