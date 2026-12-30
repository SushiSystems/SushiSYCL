/**************************************************************************/
/* ptx_loop_ends.cpp                                                      */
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
 * @file ptx_loop_ends.cpp
 * @brief Finds the branches back to a label and rewrites them with the comparison before them.
 * @author Mustafa Garip
 * @see modules/compiler/nvptx_target/README.md
 */

#include "ptx_loop_ends.hpp"

#include <cstddef>
#include <unordered_set>

namespace SushiSYCL::Compiler
{
    namespace
    {
        /// @brief Holds the parts of a line that branches on a predicate.
        struct Branch
        {
                std::string_view predicate; /**< Names the register it reads. */
                std::string_view label;     /**< Names the block it leads to. */
                bool is_on_false = false;   /**< Says that it is taken when the register is false. */
        };

        /// @brief Holds the parts of a line that compares whole numbers for equality.
        struct Comparison
        {
                std::size_t condition = 0; /**< Is where its `eq` or `ne` starts. */
                bool is_equal = false;     /**< Says that it is true for equal numbers. */
                bool is_with_zero = false; /**< Says that the second number is zero. */
        };

        /// @brief Returns the branch on a predicate in @p line, if it is one.
        std::optional<Branch> branch_in(std::string_view line)
        {
            constexpr std::string_view K_BRANCH = " bra \t";
            const std::size_t branch = line.find(K_BRANCH);
            if (!line.starts_with("\t@") || branch == std::string_view::npos)
            {
                return std::nullopt;
            }
            const std::size_t predicate = line.find('%');
            const std::size_t label = branch + K_BRANCH.size();
            return Branch{line.substr(predicate, branch - predicate),
                          line.substr(label, line.find(';') - label), line.starts_with("\t@!")};
        }

        /// @brief Returns the comparison that sets @p predicate in @p block, if one does.
        std::optional<Comparison> comparison_in(std::string_view block, std::string_view predicate)
        {
            constexpr std::string_view K_COMPARE = "\tsetp.";
            const std::size_t set = block.rfind("\t" + std::string(predicate) + ",");
            if (set == std::string_view::npos)
            {
                return std::nullopt;
            }
            const std::size_t start = block.rfind('\n', set) + 1;
            const std::string_view line = block.substr(start, block.find('\n', set) - start);
            const bool is_equal = line.starts_with("\tsetp.eq.b");
            if (!is_equal && !line.starts_with("\tsetp.ne.b"))
            {
                return std::nullopt;
            }
            return Comparison{start + K_COMPARE.size(), is_equal, line.contains(", 0;")};
        }

        /// @brief Returns how often @p body names the register @p name.
        std::size_t count_register(std::string_view body, std::string_view name)
        {
            std::size_t count = 0;
            for (std::size_t found = body.find(name); found != std::string_view::npos;
                 found = body.find(name, found + name.size()))
            {
                const std::size_t end = found + name.size();
                const bool is_longer = end < body.size() && body[end] >= '0' && body[end] <= '9';
                count += is_longer ? 0 : 1;
            }
            return count;
        }

        /**
         * @brief Returns the comparison that changes for a loop @p branch ends, if one does.
         * @param block The lines of the branch's block before it.
         * @param body The function around them.
         */
        std::optional<Comparison> changed_comparison(const Branch& branch, std::string_view block,
                                                     std::string_view body)
        {
            const std::optional<Comparison> comparison = comparison_in(block, branch.predicate);
            if (!comparison || comparison->is_equal != branch.is_on_false)
            {
                return std::nullopt;
            }
            // Another reader of the predicate needs its old value.
            const bool changes = comparison->is_equal ? count_register(body, branch.predicate) == 2
                                                      : comparison->is_with_zero;
            return changes ? comparison : std::nullopt;
        }
    } // namespace

    std::optional<std::string> with_loop_ends(std::string_view ptx)
    {
        std::string text;
        std::size_t copied = 0;
        std::size_t position = 0;
        std::size_t body = 0;
        std::size_t block = 0;
        std::unordered_set<std::string_view> labels;
        while (position < ptx.size())
        {
            const std::size_t end = ptx.find('\n', position);
            const std::size_t next = end == std::string_view::npos ? ptx.size() : end + 1;
            const std::string_view line = ptx.substr(position, end - position);
            if (line.starts_with('{'))
            {
                body = position;
                block = next;
                labels.clear();
            }
            else if (line.starts_with('$'))
            {
                labels.insert(line.substr(0, line.find(':')));
                block = next;
            }
            else if (const std::optional<Branch> branch = branch_in(line);
                     branch && labels.contains(branch->label))
            {
                const std::string_view function =
                    ptx.substr(body, ptx.find("\n}", position) - body);
                if (const std::optional<Comparison> comparison = changed_comparison(
                        *branch, ptx.substr(block, position - block), function))
                {
                    const std::size_t condition = block + comparison->condition;
                    text += ptx.substr(copied, condition - copied);
                    text += comparison->is_with_zero ? "ne.s" : "ne.b";
                    copied = condition + std::string_view("ne.b").size();
                    if (branch->is_on_false)
                    {
                        const std::size_t negation = ptx.find('!', position);
                        text += ptx.substr(copied, negation - copied);
                        copied = negation + 1;
                    }
                }
            }
            position = next;
        }
        if (copied == 0)
        {
            return std::nullopt;
        }
        text += ptx.substr(copied);
        return text;
    }
} // namespace SushiSYCL::Compiler
