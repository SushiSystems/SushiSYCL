/**************************************************************************/
/* local_memory.cpp                                                       */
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
 * @file local_memory.cpp
 * @brief Defines the memory a work-group shares.
 * @author Mustafa Garip
 * @see modules/backend/work_group_runner/README.md
 */

#include <SushiSYCL/work_group_runner/local_memory.hpp>

#include <algorithm>

#include <SushiSYCL/target_contract/local_alignment.hpp>

namespace SushiSYCL::HostBackend
{
    void LocalBlock::Delete::operator()(std::byte* bytes) const noexcept
    {
        ::operator delete(bytes, std::align_val_t{K_DYNAMIC_LOCAL_ALIGNMENT});
    }

    void* LocalBlock::reserve(std::size_t size)
    {
        if (size > size_)
        {
            const std::size_t grown = std::max(size, 2 * size_);
            bytes_.reset();
            size_ = 0;
            bytes_.reset(static_cast<std::byte*>(
                ::operator new(grown, std::align_val_t{K_DYNAMIC_LOCAL_ALIGNMENT})));
            size_ = grown;
        }
        return bytes_.get();
    }

    std::byte* LocalBlock::bytes() const noexcept
    {
        return bytes_.get();
    }

    std::size_t LocalBlock::size() const noexcept
    {
        return size_;
    }

    void* StaticLocalMemory::piece(std::uint32_t call, std::size_t size, std::size_t alignment)
    {
        if (call < pieces_.size())
        {
            return pieces_[call];
        }
        // A piece may be aligned to more than its place in the block, so room is left for that.
        const std::size_t needed = size + alignment;
        while (open_block_ < blocks_.size() &&
               blocks_[open_block_].memory.size() - blocks_[open_block_].given < needed)
        {
            ++open_block_;
        }
        if (open_block_ == blocks_.size())
        {
            blocks_.emplace_back().memory.reserve(std::max(needed, K_BLOCK_BYTES));
        }
        Block& block = blocks_[open_block_];
        void* place = block.memory.bytes() + block.given;
        std::size_t room = block.memory.size() - block.given;
        static_cast<void>(std::align(alignment, size, place, room));
        block.given = block.memory.size() - room + size;
        pieces_.push_back(place);
        return place;
    }

    void StaticLocalMemory::clear() noexcept
    {
        for (Block& block : blocks_)
        {
            block.given = 0;
        }
        pieces_.clear();
        open_block_ = 0;
    }
} // namespace SushiSYCL::HostBackend
