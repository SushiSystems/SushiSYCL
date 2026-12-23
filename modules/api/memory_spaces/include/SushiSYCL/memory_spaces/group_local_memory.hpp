/**************************************************************************/
/* group_local_memory.hpp                                                 */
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
 * @file group_local_memory.hpp
 * @brief Declares local memory a kernel asks for where it uses it.
 * @author Mustafa Garip
 * @see modules/api/memory_spaces/README.md
 */

#pragma once

#include <cstddef>
#include <new>
#include <type_traits>
#include <utility>

#include <SushiSYCL/index_space/group.hpp>
#include <SushiSYCL/memory_spaces/multi_ptr.hpp>
#include <SushiSYCL/work_groups/barrier.hpp>
#include <SushiSYCL/work_groups/group_kinds.hpp>
#include <SushiSYCL/work_groups/local_memory.hpp>

/// @brief Says that the extension with the two functions below is there, in its first version.
#define SYCL_EXT_ONEAPI_LOCAL_MEMORY 1

namespace SushiSYCL::Api
{
    /// @brief Holds the bytes of an @p Object that is not there yet.
    template <typename Object>
    struct ObjectRoom
    {
            alignas(Object) unsigned char bytes[sizeof(Object)]; /**< Hold the object. */
    };
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi
        {
            /**
             * @brief Returns an object the work-group shares; its value is not set.
             *
             * Every call gives an object of its own.
             *
             * @tparam Object A type without a constructor and a destructor.
             * @pre Every work-item of the group makes the same calls in the same order.
             */
            template <typename Object, int Dimensions>
            [[nodiscard, gnu::always_inline]] inline local_ptr<Object>
            group_local_memory_for_overwrite(group<Dimensions> /*group*/)
            {
                return local_ptr<Object>(&SushiSYCL::local_memory<Object>(SushiSYCL::WorkGroup()));
            }

            /**
             * @brief Returns an object the work-group shares, made from @p arguments.
             *
             * Every call gives an object of its own, and waits for the whole group.
             *
             * @tparam Object A type without a destructor.
             * @pre Every work-item of the group makes the same calls in the same order.
             */
            template <typename Object, int Dimensions, typename... Arguments>
            [[nodiscard, gnu::always_inline]] inline local_ptr<Object>
            group_local_memory(group<Dimensions> group, Arguments&&... arguments)
            {
                static_assert(std::is_trivially_destructible_v<Object>,
                              "Nothing destroys an object in local memory.");
                auto& room = SushiSYCL::local_memory<SushiSYCL::Api::ObjectRoom<Object>>(
                    SushiSYCL::WorkGroup());
                if (group.leader())
                {
                    ::new (static_cast<void*>(room.bytes))
                        Object{std::forward<Arguments>(arguments)...};
                }
                SushiSYCL::barrier(SushiSYCL::WorkGroup());
                return local_ptr<Object>(std::launder(reinterpret_cast<Object*>(room.bytes)));
            }
        } // namespace ext::oneapi
    } // namespace sushisycl_v0
} // namespace sycl
