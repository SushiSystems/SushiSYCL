/**************************************************************************/
/* fiber_set_linux.cpp                                                    */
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
 * @file fiber_set_linux.cpp
 * @brief Defines the fibers of one thread over mapped stacks and a register switch.
 * @author Mustafa Garip
 * @see modules/foundation/fiber/README.md
 */

#include <SushiSYCL/fiber/fiber_set.hpp>

#if defined(__linux__)

#include <new>
#include <utility>
#include <vector>

#include <sys/mman.h>
#include <unistd.h>

#include "sanitizer_switch.hpp"
#include "stack_switch.hpp"

namespace SushiSYCL
{
    namespace
    {
        /// @brief Counts the stacks one mapping holds.
        constexpr std::size_t K_STACKS_PER_SLAB = 256;

        /// @brief Counts the fibers whose stack ends at a page nobody may touch.
        constexpr std::size_t K_GUARDED_STACKS = 64;

        /// @brief Owns the address space of `K_STACKS_PER_SLAB` stacks.
        class StackSlab final
        {
            public:
                /// @brief Maps stacks of @p stack_size bytes; a page is committed when it is touched.
                explicit StackSlab(std::size_t stack_size)
                    : size_(K_STACKS_PER_SLAB * stack_size),
                      bytes_(mmap(nullptr, size_, PROT_READ | PROT_WRITE,
                                  MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_STACK, -1, 0))
                {
                    if (bytes_ == MAP_FAILED)
                    {
                        throw std::bad_alloc();
                    }
                    // A huge page would commit the memory of several stacks at the first touch.
                    static_cast<void>(madvise(bytes_, size_, MADV_NOHUGEPAGE));
                }

                StackSlab(const StackSlab&) = delete;
                StackSlab& operator=(const StackSlab&) = delete;
                StackSlab& operator=(StackSlab&&) = delete;

                /// @brief Takes the mapping of @p other.
                StackSlab(StackSlab&& other) noexcept
                    : size_(other.size_), bytes_(std::exchange(other.bytes_, MAP_FAILED))
                {
                }

                ~StackSlab()
                {
                    if (bytes_ != MAP_FAILED)
                    {
                        munmap(bytes_, size_);
                    }
                }

                /// @brief Returns the lowest byte of the stack @p index.
                [[nodiscard]] std::byte* stack(std::size_t index) const noexcept
                {
                    return static_cast<std::byte*>(bytes_) + index * (size_ / K_STACKS_PER_SLAB);
                }

            private:
                std::size_t size_;
                void* bytes_;
        };

        /// @brief Holds one place of a set.
        struct Place
        {
                void* stack_pointer = nullptr; /**< Is where the registers are kept. */
                SanitizerContext sanitizer;    /**< Is what the sanitizers know of the place. */
        };
    } // namespace

    /// @brief Holds the places and their stacks.
    struct FiberSet::State
    {
            std::size_t stack_size;                            /**< Counts the bytes of a stack. */
            Body body;                                         /**< Runs on every fiber. */
            void* context;                                     /**< Goes to `body`. */
            std::vector<StackSlab> slabs;                      /**< Holds the stacks. */
            std::vector<Place> places = std::vector<Place>(1); /**< Holds the places in order. */
            std::uint32_t running = K_THREAD;                  /**< Is the place that runs. */
            std::uint32_t left = K_THREAD; /**< Is the place the last switch suspended. */

            /// @brief Runs the body of the state @p parameter points to.
            static void start(void* parameter) noexcept
            {
                auto* const state = static_cast<State*>(parameter);
                state->arrive();
                state->body(state->context);
            }

            /// @brief Tells the sanitizers that the running place has arrived on its stack.
            void arrive() noexcept
            {
                finish_switch(places[running].sanitizer, places[left].sanitizer);
            }
    };

    FiberSet::FiberSet(std::size_t stack_size, Body body, void* context)
        : state_(std::make_unique<State>(stack_size, body, context))
    {
    }

    FiberSet::~FiberSet()
    {
        for (std::size_t place = K_THREAD + 1; place < state_->places.size(); ++place)
        {
            forget_fiber(state_->places[place].sanitizer);
        }
    }

    std::uint32_t FiberSet::add()
    {
        State& state = *state_;
        const std::size_t index = state.places.size() - 1;
        if (index == state.slabs.size() * K_STACKS_PER_SLAB)
        {
            state.slabs.emplace_back(state.stack_size);
        }
        std::byte* const stack =
            state.slabs[index / K_STACKS_PER_SLAB].stack(index % K_STACKS_PER_SLAB);
        if (index < K_GUARDED_STACKS)
        {
            // A guard the system refuses leaves the stack usable.
            static_cast<void>(
                mprotect(stack, static_cast<std::size_t>(sysconf(_SC_PAGESIZE)), PROT_NONE));
        }
        Place& place = state.places.emplace_back();
        place.stack_pointer = prepare_stack(stack + state.stack_size, &State::start, &state);
        place.sanitizer = describe_fiber(stack, state.stack_size);
        return static_cast<std::uint32_t>(index + 1);
    }

    void FiberSet::enter()
    {
        state_->places[K_THREAD].sanitizer = describe_thread();
    }

    void FiberSet::switch_to(std::uint32_t place) noexcept
    {
        State& state = *state_;
        state.left = std::exchange(state.running, place);
        Place& from = state.places[state.left];
        const Place& to = state.places[place];
        start_switch(from.sanitizer, to.sanitizer);
        sushisycl_switch_stack(&from.stack_pointer, to.stack_pointer);
        state.arrive();
    }
} // namespace SushiSYCL

#endif
