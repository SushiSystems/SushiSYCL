/**************************************************************************/
/* command_slot.hpp                                                       */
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
 * @file command_slot.hpp
 * @brief Declares the place where a command group keeps its command until it ends.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <cstddef>
#include <new>
#include <type_traits>
#include <utility>

#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/queues/queue_commands.hpp>

namespace SushiSYCL::Api
{
    /// @brief Keeps one function that gives a command, in place when it is small enough.
    class CommandSlot final
    {
        public:
            CommandSlot() noexcept = default;
            CommandSlot(const CommandSlot&) = delete;
            CommandSlot& operator=(const CommandSlot&) = delete;
            CommandSlot(CommandSlot&&) = delete;
            CommandSlot& operator=(CommandSlot&&) = delete;

            ~CommandSlot()
            {
                if (is_in_place_)
                {
                    kept_->~Kept();
                }
                else
                {
                    delete kept_;
                }
            }

            /// @brief Keeps @p give, which is called with a `QueueCommands&`.
            /// @throws sycl::exception with `errc::invalid` when there is a command already.
            template <typename Give>
            void keep(Give give)
            {
                if (kept_ != nullptr)
                {
                    throw sycl::exception(sycl::make_error_code(sycl::errc::invalid),
                                          "a command group has one command, and this is the "
                                          "second");
                }
                using Function = KeptFunction<Give>;
                if constexpr (sizeof(Function) <= K_ROOM &&
                              alignof(Function) <= alignof(std::max_align_t))
                {
                    kept_ = ::new (static_cast<void*>(room_)) Function(std::move(give));
                    is_in_place_ = true;
                }
                else
                {
                    kept_ = new Function(std::move(give));
                }
            }

            /// @brief Gives the command to @p commands, if there is one; a function may give away
            /// what it holds, so it is called once.
            void give_to(QueueCommands& commands)
            {
                if (kept_ != nullptr)
                {
                    kept_->give_to(commands);
                }
            }

        private:
            /// @brief Counts the bytes of a function kept in place: a kernel of 60 pointers.
            static constexpr std::size_t K_ROOM = 512;

            /// @brief Gives a command of any kind.
            class Kept
            {
                public:
                    virtual ~Kept() = default;

                    /// @brief Gives the command to @p commands.
                    virtual void give_to(QueueCommands& commands) = 0;
            };

            /// @brief Gives the command of the function @p Give.
            template <typename Give>
            class KeptFunction final : public Kept
            {
                public:
                    /// @brief Keeps @p give.
                    explicit KeptFunction(Give give) : give_(std::move(give))
                    {
                    }

                    void give_to(QueueCommands& commands) override
                    {
                        give_(commands);
                    }

                private:
                    Give give_;
            };

            Kept* kept_ = nullptr;
            bool is_in_place_ = false;
            alignas(std::max_align_t) unsigned char room_[K_ROOM];
    };
} // namespace SushiSYCL::Api
