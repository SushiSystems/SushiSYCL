/**************************************************************************/
/* atomic_uses.hpp                                                        */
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
 * @file atomic_uses.hpp
 * @brief Declares a function that changes objects of each type in each memory.
 * @author Mustafa Garip
 * @see tests/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/target_contract/memory_space.hpp>

#include "target_uses.hpp"

/// @brief Changes an object of each type an atomic operation takes, in the memory @p Space.
template <typename Target, SushiSYCL::MemorySpace Space>
void use_atomic_types(std::int32_t* word, std::uint64_t* wide, float* real, double* precise)
{
    use_atomics<Target>(word, 1, Space);
    use_atomics<Target>(reinterpret_cast<std::uint32_t*>(word), 1U, Space);
    use_atomics<Target>(reinterpret_cast<std::int64_t*>(wide), std::int64_t{1}, Space);
    use_atomics<Target>(wide, std::uint64_t{1}, Space);
    use_atomics<Target>(real, 1.0F, Space);
    use_atomics<Target>(precise, 1.0, Space);
    static_cast<void>(Target::atomic_add(
        reinterpret_cast<int**>(wide), 4,
        {SushiSYCL::MemoryOrder::Relaxed, SushiSYCL::MemoryScope::Device, Space}));
}

/// @brief Changes objects in every memory a work-item reaches.
template <typename Target>
void use_atomic_memories(std::int32_t* word, std::uint64_t* wide, float* real, double* precise)
{
    use_atomic_types<Target, SushiSYCL::MemorySpace::Global>(word, wide, real, precise);
    use_atomic_types<Target, SushiSYCL::MemorySpace::Local>(word, wide, real, precise);
    use_atomic_types<Target, SushiSYCL::MemorySpace::Private>(word, wide, real, precise);
    use_atomic_types<Target, SushiSYCL::MemorySpace::Generic>(word, wide, real, precise);
}
