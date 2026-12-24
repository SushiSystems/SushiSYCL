/**************************************************************************/
/* spirv_group_sizes.cpp                                                  */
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
 * @file spirv_group_sizes.cpp
 * @brief Follows the calls from each entry point to the functions that name a size.
 * @author Mustafa Garip
 * @see modules/compiler/spirv_target/README.md
 */

#include "spirv_group_sizes.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <map>
#include <set>
#include <utility>
#include <vector>

#include "spirv_instructions.hpp"

namespace SushiSYCL::Compiler
{
    namespace
    {
        constexpr std::uint32_t K_NAME = 5;
        constexpr std::uint32_t K_ENTRY_POINT = 15;
        constexpr std::uint32_t K_EXECUTION_MODE = 16;
        constexpr std::uint32_t K_CAPABILITY = 17;
        constexpr std::uint32_t K_FUNCTION = 54;
        constexpr std::uint32_t K_FUNCTION_CALL = 57;
        constexpr std::uint32_t K_LOCAL_SIZE = 17;
        constexpr std::uint32_t K_SUBGROUP_SIZE = 35;
        constexpr std::uint32_t K_SUBGROUP_DISPATCH = 58;

        /// @brief Holds a size as SPIR-V states it.
        struct SizeMode
        {
                std::uint32_t mode;                 /**< Numbers the execution mode. */
                std::vector<std::uint32_t> numbers; /**< Holds its operands. */
        };

        /// @brief Holds what one function calls.
        struct FunctionCalls
        {
                std::vector<std::uint32_t> functions; /**< Names other functions. */
                std::vector<std::uint32_t> sizes;     /**< Names functions that name a size. */
        };

        /// @brief Appends @p word to @p bytes, the lowest byte first.
        void append_word(std::string& bytes, std::uint32_t word)
        {
            for (std::size_t byte = 0; byte < SpirvInstructions::K_WORD; ++byte)
            {
                bytes += static_cast<char>(word >> byte * 8U & 0xFFU);
            }
        }

        /// @brief Returns the numbers among the template arguments of a mangled name, given from the
        /// first argument on, such as `Lj32ELj4ELj1EEEvv`.
        std::vector<std::uint32_t> numbers_of(std::string_view arguments)
        {
            std::vector<std::uint32_t> numbers;
            while (arguments.starts_with("Lj"))
            {
                arguments.remove_prefix(2);
                std::uint32_t number = 0;
                while (!arguments.empty() && arguments.front() >= '0' && arguments.front() <= '9')
                {
                    number = number * 10 + static_cast<std::uint32_t>(arguments.front() - '0');
                    arguments.remove_prefix(1);
                }
                numbers.push_back(number);
                arguments.remove_prefix(arguments.empty() ? 0 : 1);
            }
            return numbers;
        }

        /// @brief Returns the size the function called @p name names, or nothing.
        std::optional<SizeMode> size_of(std::string_view name)
        {
            constexpr std::string_view K_GROUP = "_ZN9SushiSYCL11TargetSpirv19required_group_sizeI";
            constexpr std::string_view K_SUB_GROUP =
                "_ZN9SushiSYCL11TargetSpirv23required_sub_group_sizeI";
            std::optional<SizeMode> size;
            if (name.starts_with(K_GROUP))
            {
                size = {K_LOCAL_SIZE, numbers_of(name.substr(K_GROUP.size()))};
            }
            else if (name.starts_with(K_SUB_GROUP))
            {
                size = {K_SUBGROUP_SIZE, numbers_of(name.substr(K_SUB_GROUP.size()))};
            }
            return size;
        }

        /// @brief Finds the functions of a module that name a size, and who calls whom.
        class CallGraph final
        {
            public:
                /// @brief Reads @p instructions.
                explicit CallGraph(const SpirvInstructions& instructions)
                {
                    std::uint32_t function = 0;
                    for (const SpirvInstruction& instruction : instructions.list())
                    {
                        if (instruction.opcode == K_NAME)
                        {
                            if (std::optional<SizeMode> size =
                                    size_of(instructions.text(instruction, 2)))
                            {
                                sizes_.emplace(instructions.word(instruction, 1), std::move(*size));
                            }
                        }
                        else if (instruction.opcode == K_FUNCTION)
                        {
                            function = instructions.word(instruction, 2);
                        }
                        else if (instruction.opcode == K_FUNCTION_CALL)
                        {
                            const std::uint32_t callee = instructions.word(instruction, 3);
                            FunctionCalls& calls = calls_[function];
                            (names_a_size(callee) ? calls.sizes : calls.functions)
                                .push_back(callee);
                        }
                    }
                }

                /// @brief Returns whether @p function names a size.
                [[nodiscard]] bool names_a_size(std::uint32_t function) const
                {
                    return sizes_.contains(function);
                }

                /// @brief Returns whether any function does.
                [[nodiscard]] bool has_sizes() const noexcept
                {
                    return !sizes_.empty();
                }

                /// @brief Returns the sizes the kernel @p entry fixes, at most one of each mode.
                [[nodiscard]] std::map<std::uint32_t, std::vector<std::uint32_t>>
                sizes_of(std::uint32_t entry) const
                {
                    std::map<std::uint32_t, std::vector<std::uint32_t>> found;
                    std::set<std::uint32_t> seen{entry};
                    std::vector<std::uint32_t> waiting{entry};
                    while (!waiting.empty())
                    {
                        const auto calls = calls_.find(waiting.back());
                        waiting.pop_back();
                        if (calls == calls_.end())
                        {
                            continue;
                        }
                        for (const std::uint32_t callee : calls->second.sizes)
                        {
                            const SizeMode& size = sizes_.at(callee);
                            found.emplace(size.mode, size.numbers);
                        }
                        std::ranges::copy_if(calls->second.functions, std::back_inserter(waiting),
                                             [&seen](std::uint32_t callee)
                                             {
                                                 return seen.insert(callee).second;
                                             });
                    }
                    return found;
                }

            private:
                std::map<std::uint32_t, SizeMode> sizes_;
                std::map<std::uint32_t, FunctionCalls> calls_;
        };
    } // namespace

    std::optional<std::string> with_group_sizes(std::string_view module,
                                                const SpirvInstructions& instructions)
    {
        const CallGraph graph(instructions);
        if (!graph.has_sizes())
        {
            return std::nullopt;
        }
        std::string modes;
        std::size_t last_entry = 0;
        bool fixes_sub_groups = false;
        for (const SpirvInstruction& instruction : instructions.list())
        {
            if (instruction.opcode == K_ENTRY_POINT)
            {
                const std::uint32_t entry = instructions.word(instruction, 2);
                for (const auto& [mode, numbers] : graph.sizes_of(entry))
                {
                    const auto length = static_cast<std::uint32_t>(3 + numbers.size());
                    append_word(modes, length << 16U | K_EXECUTION_MODE);
                    append_word(modes, entry);
                    append_word(modes, mode);
                    std::ranges::for_each(numbers,
                                          [&modes](std::uint32_t number)
                                          {
                                              append_word(modes, number);
                                          });
                    fixes_sub_groups = fixes_sub_groups || mode == K_SUBGROUP_SIZE;
                }
                last_entry = instruction.position;
            }
        }
        std::string result(
            module.substr(0, SpirvInstructions::K_HEADER_WORDS * SpirvInstructions::K_WORD));
        if (fixes_sub_groups)
        {
            append_word(result, 2U << 16U | K_CAPABILITY);
            append_word(result, K_SUBGROUP_DISPATCH);
        }
        for (const SpirvInstruction& instruction : instructions.list())
        {
            if (instruction.opcode != K_FUNCTION_CALL ||
                !graph.names_a_size(instructions.word(instruction, 3)))
            {
                result += instructions.bytes(instruction);
            }
            if (instruction.position == last_entry)
            {
                result += modes;
            }
        }
        return result;
    }
} // namespace SushiSYCL::Compiler
