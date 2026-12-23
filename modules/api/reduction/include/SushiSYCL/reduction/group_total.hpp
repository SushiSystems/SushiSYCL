/**************************************************************************/
/* group_total.hpp                                                        */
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
 * @file group_total.hpp
 * @brief Declares how the partial values of the work-items reach the variables.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/combining_tree/combine_groups.hpp>
#include <SushiSYCL/commands/scratch_request.hpp>
#include <SushiSYCL/work_groups/group_algorithms.hpp>
#include <SushiSYCL/work_groups/group_kinds.hpp>

namespace SushiSYCL::Api
{
    /// @brief Combines the partial values of a kernel's groups and finishes its reductions.
    /// @tparam Terms A `TermPack`.
    template <typename Terms>
    class GroupTotal final
    {
        public:
            using Partial = typename Terms::Partial;

            /// @brief Finishes @p terms once @p groups groups have given their values.
            GroupTotal(const Terms& terms, std::uint64_t groups) : terms_(terms), groups_(groups)
            {
            }

            /// @brief Returns the reductions.
            [[nodiscard]] const Terms& terms() const noexcept
            {
                return terms_;
            }

            /// @brief Returns the number of groups.
            [[nodiscard]] std::uint64_t groups() const noexcept
            {
                return groups_;
            }

            /// @brief Returns the memory the groups meet in.
            [[nodiscard]] ScratchSize scratch_size() const noexcept
            {
                return combining_scratch<Partial>(groups_);
            }

            /// @brief Lets the groups meet in @p memory.
            void take_scratch(const ScratchMemory& memory) noexcept
            {
                memory_ = memory;
            }

            /// @brief Gives what all work-items of @p group have combined; one of them calls it.
            void add_group(std::uint64_t group, const Partial& partial) const
            {
                combine_groups(memory_, groups_, group, partial, Merge{this},
                               [this](const Partial& total)
                               {
                                   terms_.finish(total);
                               });
            }

            /// @brief Gives what one work-item of @p group has combined; each of them calls it.
            /// @param leads Whether it is the one that goes on for the group.
            void add_item(std::uint64_t group, bool leads, const Partial& partial) const
            {
                const Partial total = reduce(WorkGroup{}, partial, Merge{this});
                if (leads)
                {
                    add_group(group, total);
                }
            }

        private:
            /// @brief Combines two partial values, the earlier one first.
            struct Merge
            {
                    const GroupTotal* owner; /**< Holds the reductions. */

                    /// @brief Returns @p earlier combined with @p later.
                    Partial operator()(Partial earlier, const Partial& later) const
                    {
                        owner->terms_.merge(earlier, later);
                        return earlier;
                    }
            };

            Terms terms_;
            ScratchMemory memory_;
            std::uint64_t groups_;
    };
} // namespace SushiSYCL::Api
