/**************************************************************************/
/* host_task_marks.hpp                                                    */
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
 * @file host_task_marks.hpp
 * @brief Declares the marks of the host tasks that run beside the lanes of a queue.
 * @author Mustafa Garip
 * @see modules/api/shared_queue/README.md
 */

#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/mark.hpp>

namespace SushiSYCL::Api
{
    /// @brief Finds the end of a host task by the number of its submission; its queue's lock guards
    /// it.
    class HostTaskMarks final
    {
        public:
            /// @brief Keeps @p mark for the task @p submission, which is newer than the ones before.
            void add(std::uint64_t submission, const Runtime::Mark& mark);

            /// @brief Returns the mark of the task @p submission, or nothing once it was forgotten.
            [[nodiscard]] std::optional<Runtime::Mark> find(std::uint64_t submission) const;

            /// @brief Adds the marks that are kept to @p marks.
            void list(std::vector<Runtime::Mark>& marks) const;

            /// @brief Forgets the tasks that have ended and adds their failures to @p failures.
            void take_ended(std::vector<Status>& failures);

        private:
            /// @brief Joins a task with its mark.
            struct Entry
            {
                    std::uint64_t submission; /**< Numbers the submission of the task. */
                    Runtime::Mark mark;       /**< Marks its end. */
            };

            std::vector<Entry> entries_;
    };
} // namespace SushiSYCL::Api
