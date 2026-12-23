/**************************************************************************/
/* held_commands.hpp                                                      */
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
 * @file held_commands.hpp
 * @brief Declares the commands of a queue that a point holds back.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <atomic>
#include <functional>
#include <list>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

#include <SushiSYCL/submission/issue_waiter.hpp>
#include <SushiSYCL/submission/mark.hpp>

namespace SushiSYCL::Runtime
{
    class IssueWaiters;

    /// @brief Is a command that waits for its turn.
    struct HeldCommand
    {
            std::optional<Mark> behind; /**< Holds the command back until it is issued. */
            std::move_only_function<void()> issue; /**< Gives the command; it throws nothing. */
            std::optional<Mark> point;             /**< Is issued by the command, if any. */
    };

    /**
     * @brief Keeps the commands of a queue in their order while a point holds the first one back.
     *
     * The owner of the queue adds commands. The thread that issues the point gives them, and from
     * the moment nothing is held any more the owner gives its commands itself.
     */
    class HeldCommands final : public IssueWaiter, public std::enable_shared_from_this<HeldCommands>
    {
        public:
            /// @brief Returns whether a command given by the owner now would pass a held one.
            [[nodiscard]] bool is_held() const noexcept;

            /// @brief Adds @p command behind the held ones.
            /// @return False when nothing is held any more, so that the owner gives it itself.
            [[nodiscard]] bool join(HeldCommand command);

            /// @brief Adds @p command and holds the ones after it until it has been given.
            void hold(HeldCommand command);

            /// @brief Calls @p give while no other thread gives a held command.
            template <typename Give>
            auto give_alone(const Give& give)
            {
                const std::scoped_lock lock(mutex_);
                return give();
            }

            /// @brief Blocks the calling thread until nothing is held.
            void wait_until_released() const noexcept;

            /// @brief Adds the marks that hold a command back to @p blockers, up to the command that
            /// issues @p point, or all of them for null.
            void list_blockers(const MarkRecord* point, std::vector<Mark>& blockers) const;

            /// @brief Gives the held commands up to the next one that is held back.
            void resume() noexcept override;

        private:
            /// @brief Gives the commands that nothing holds back and moves them to @p given.
            /// @pre The lock is held.
            void give_free(std::list<HeldCommand>& given) noexcept;

            /// @brief Opens the points of @p given and adds who waited for them to @p woken.
            static void open_points(const std::list<HeldCommand>& given,
                                    IssueWaiters& woken) noexcept;

            std::atomic<bool> is_held_{false};
            mutable std::mutex mutex_;
            std::list<HeldCommand> commands_;
    };
} // namespace SushiSYCL::Runtime
