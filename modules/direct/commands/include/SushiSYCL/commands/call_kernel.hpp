/**************************************************************************/
/* call_kernel.hpp                                                        */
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
 * @file call_kernel.hpp
 * @brief Calls the function object a kernel was launched with.
 * @author Mustafa Garip
 * @see docs/design/COMPILATION/CODE_GENERATION.md
 */

#pragma once

#if defined(__has_cpp_attribute)
#if __has_cpp_attribute(clang::always_inline)
/// @brief Puts the body of the called function where the call stands.
#define SUSHISYCL_INLINE_CALL [[clang::always_inline]]
#endif
#endif
#if !defined(SUSHISYCL_INLINE_CALL)
#define SUSHISYCL_INLINE_CALL
#endif

namespace SushiSYCL
{
    /**
     * @brief Calls @p kernel with @p items, its body in place of the call.
     *
     * A call in device code would pass the captures through the memory of each work-item.
     */
    template <typename Kernel, typename... Items>
    [[gnu::always_inline]] constexpr void call_kernel(const Kernel& kernel, Items&&... items)
    {
        SUSHISYCL_INLINE_CALL kernel(static_cast<Items&&>(items)...);
    }
} // namespace SushiSYCL

#undef SUSHISYCL_INLINE_CALL
