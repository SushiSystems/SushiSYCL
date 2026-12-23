/**************************************************************************/
/* fiber_set.hpp                                                          */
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
 * @file fiber_set.hpp
 * @brief Declares the fibers of one thread and the switch between them.
 * @author Mustafa Garip
 * @see modules/foundation/fiber/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

namespace SushiSYCL
{
    /**
     * @brief Keeps fibers, each with a stack of its own, and switches one thread between them.
     *
     * A switch makes no system call. Exactly one place runs, and the others stay suspended in their
     * last switch. The thread that enters the set is the only one that switches it.
     */
    class FiberSet final
    {
        public:
            /// @brief Is the code of every fiber; it never returns and throws nothing.
            using Body = void (*)(void* context) noexcept;

            /// @brief Is the place of the thread itself; the fibers follow from 1 on.
            static constexpr std::uint32_t K_THREAD = 0;

            /**
             * @brief Holds the thread's place and no fiber.
             *
             * @param stack_size Counts the bytes of address space of one stack, a multiple of 64 KiB;
             * memory is committed as a stack grows.
             */
            FiberSet(std::size_t stack_size, Body body, void* context);

            FiberSet(const FiberSet&) = delete;
            FiberSet& operator=(const FiberSet&) = delete;
            FiberSet(FiberSet&&) = delete;
            FiberSet& operator=(FiberSet&&) = delete;

            /// @brief Ends every fiber where it is suspended; no destructor on its stack runs.
            /// @pre The thread's place runs, or the thread has ended.
            ~FiberSet();

            /**
             * @brief Adds a fiber that starts at the body when it is first switched to.
             *
             * @return The place of the fiber, one more than the last one.
             * @throws std::bad_alloc The system has no room for another stack.
             */
            [[nodiscard]] std::uint32_t add();

            /// @brief Lets the calling thread switch to the fibers; it is called once, before that.
            /// @throws std::bad_alloc The system has no memory to let the thread switch.
            void enter();

            /// @brief Suspends the running place and goes on with @p place where it was suspended.
            /// @pre @p place is suspended, and the calling thread entered the set.
            void switch_to(std::uint32_t place) noexcept;

        private:
            struct State;
            std::unique_ptr<State> state_;
    };
} // namespace SushiSYCL
