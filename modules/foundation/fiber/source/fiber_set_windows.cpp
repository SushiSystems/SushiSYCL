/**************************************************************************/
/* fiber_set_windows.cpp                                                  */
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
 * @file fiber_set_windows.cpp
 * @brief Defines the fibers of one thread over those of Windows.
 * @author Mustafa Garip
 * @see modules/foundation/fiber/README.md
 */

#include <SushiSYCL/fiber/fiber_set.hpp>

#if defined(_WIN32)

#include <new>
#include <vector>

#if !defined(NOMINMAX)
#define NOMINMAX
#endif
#if !defined(WIN32_LEAN_AND_MEAN)
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace SushiSYCL
{
    namespace
    {
        /// @brief Counts the bytes of a new stack that are committed at once.
        constexpr std::size_t K_COMMITTED_BYTES = 8192;

        /// @brief Lets a thread switch to fibers until it ends.
        class ThreadConversion final
        {
            public:
                /// @brief Turns the calling thread into a fiber unless it is one.
                ThreadConversion() : is_ours_(IsThreadAFiber() == FALSE)
                {
                    if (is_ours_ &&
                        ConvertThreadToFiberEx(nullptr, FIBER_FLAG_FLOAT_SWITCH) == nullptr)
                    {
                        throw std::bad_alloc();
                    }
                }

                ThreadConversion(const ThreadConversion&) = delete;
                ThreadConversion& operator=(const ThreadConversion&) = delete;
                ThreadConversion(ThreadConversion&&) = delete;
                ThreadConversion& operator=(ThreadConversion&&) = delete;

                /// @brief Turns the thread back when the constructor turned it.
                ~ThreadConversion()
                {
                    if (is_ours_)
                    {
                        ConvertFiberToThread();
                    }
                }

            private:
                bool is_ours_;
        };
    } // namespace

    /// @brief Holds the handles of the places.
    struct FiberSet::State
    {
            std::size_t stack_size;             /**< Counts the bytes of a stack. */
            Body body;                          /**< Runs on every fiber. */
            void* context;                      /**< Goes to `body`. */
            std::vector<void*> places{nullptr}; /**< Holds a handle per place, the thread first. */

            /// @brief Runs the body of the state @p parameter points to.
            static void CALLBACK start(void* parameter)
            {
                const auto* const state = static_cast<const State*>(parameter);
                state->body(state->context);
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
            DeleteFiber(state_->places[place]);
        }
    }

    std::uint32_t FiberSet::add()
    {
        std::vector<void*>& places = state_->places;
        places.push_back(nullptr);
        places.back() = CreateFiberEx(K_COMMITTED_BYTES, state_->stack_size,
                                      FIBER_FLAG_FLOAT_SWITCH, &State::start, state_.get());
        if (places.back() == nullptr)
        {
            places.pop_back();
            throw std::bad_alloc();
        }
        return static_cast<std::uint32_t>(places.size() - 1);
    }

    void FiberSet::enter()
    {
        thread_local const ThreadConversion conversion;
        state_->places[K_THREAD] = GetCurrentFiber();
    }

    void FiberSet::switch_to(std::uint32_t place) noexcept
    {
        SwitchToFiber(state_->places[place]);
    }
} // namespace SushiSYCL

#endif
