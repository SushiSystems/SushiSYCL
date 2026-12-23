/**************************************************************************/
/* sanitizer_switch.hpp                                                   */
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
 * @file sanitizer_switch.hpp
 * @brief Tells AddressSanitizer and ThreadSanitizer that a thread changes its stack.
 * @author Mustafa Garip
 * @see modules/foundation/fiber/README.md
 */

#pragma once

#include <cstddef>

#if defined(__has_feature)
#define SUSHISYCL_HAS_FEATURE(feature) __has_feature(feature)
#else
#define SUSHISYCL_HAS_FEATURE(feature) 0
#endif

/// @brief Is 1 in a build with AddressSanitizer.
#if defined(__SANITIZE_ADDRESS__) || SUSHISYCL_HAS_FEATURE(address_sanitizer)
#define SUSHISYCL_ADDRESS_SANITIZER 1
#include <sanitizer/common_interface_defs.h>
#else
#define SUSHISYCL_ADDRESS_SANITIZER 0
#endif

/// @brief Is 1 in a build with ThreadSanitizer.
#if defined(__SANITIZE_THREAD__) || SUSHISYCL_HAS_FEATURE(thread_sanitizer)
#define SUSHISYCL_THREAD_SANITIZER 1
#include <sanitizer/tsan_interface.h>
#else
#define SUSHISYCL_THREAD_SANITIZER 0
#endif

namespace SushiSYCL
{
    /// @brief Holds what the sanitizers know of one stack; empty without one.
    struct SanitizerContext
    {
#if SUSHISYCL_ADDRESS_SANITIZER
            const void* stack_bottom = nullptr; /**< Points to the lowest byte of the stack. */
            std::size_t stack_size = 0;         /**< Counts the bytes of the stack. */
            void* fake_stack = nullptr;         /**< Is what the last switch away gave. */
#endif
#if SUSHISYCL_THREAD_SANITIZER
            void* fiber = nullptr; /**< Names the stack to ThreadSanitizer. */
#endif
    };

    /// @brief Describes a new stack of @p size bytes from @p bottom on.
    [[nodiscard]] inline SanitizerContext describe_fiber([[maybe_unused]] const void* bottom,
                                                         [[maybe_unused]] std::size_t size) noexcept
    {
        SanitizerContext context;
#if SUSHISYCL_ADDRESS_SANITIZER
        context.stack_bottom = bottom;
        context.stack_size = size;
#endif
#if SUSHISYCL_THREAD_SANITIZER
        context.fiber = __tsan_create_fiber(0);
#endif
        return context;
    }

    /// @brief Describes the stack of the calling thread, whose bounds the first switch away gives.
    [[nodiscard]] inline SanitizerContext describe_thread() noexcept
    {
        SanitizerContext context;
#if SUSHISYCL_THREAD_SANITIZER
        context.fiber = __tsan_get_current_fiber();
#endif
        return context;
    }

    /// @brief Ends what `describe_fiber` began.
    inline void forget_fiber([[maybe_unused]] const SanitizerContext& context) noexcept
    {
#if SUSHISYCL_THREAD_SANITIZER
        __tsan_destroy_fiber(context.fiber);
#endif
    }

    /// @brief Is called right before the thread leaves the stack of @p from for that of @p to.
    /// @pre It is inlined, since a call would return on the other stack for ThreadSanitizer.
    [[gnu::always_inline]] inline void start_switch([[maybe_unused]] SanitizerContext& from,
                                                    [[maybe_unused]] const SanitizerContext& to)
    {
#if SUSHISYCL_ADDRESS_SANITIZER
        __sanitizer_start_switch_fiber(&from.fake_stack, to.stack_bottom, to.stack_size);
#endif
#if SUSHISYCL_THREAD_SANITIZER
        __tsan_switch_to_fiber(to.fiber, 0);
#endif
    }

    /// @brief Is called first on the stack of @p here, which the thread reached from @p left.
    inline void finish_switch([[maybe_unused]] SanitizerContext& here,
                              [[maybe_unused]] SanitizerContext& left) noexcept
    {
#if SUSHISYCL_ADDRESS_SANITIZER
        __sanitizer_finish_switch_fiber(here.fake_stack, &left.stack_bottom, &left.stack_size);
#endif
    }
} // namespace SushiSYCL

#undef SUSHISYCL_HAS_FEATURE
