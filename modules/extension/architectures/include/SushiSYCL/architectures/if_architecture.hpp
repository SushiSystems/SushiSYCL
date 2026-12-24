/**************************************************************************/
/* if_architecture.hpp                                                    */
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
 * @file if_architecture.hpp
 * @brief Calls a function in the kernels of the architectures a condition names.
 * @author Mustafa Garip
 * @see modules/extension/architectures/README.md
 */

#pragma once

#include <SushiSYCL/architectures/architecture_conditions.hpp>

namespace SushiSYCL::Extension
{
    /**
     * @brief Continues a chain of conditions; @p IsDecided says that one before it held.
     *
     * A function whose condition does not hold is not instantiated.
     */
    template <bool IsDecided>
    class ArchitectureChain final
    {
        public:
            /// @brief Calls @p function when no condition of the chain held.
            template <typename Function>
            constexpr void otherwise([[maybe_unused]] Function function) const
            {
                if constexpr (!IsDecided)
                {
                    function();
                }
            }

            /// @brief Calls @p function for the first condition of the chain that holds.
            template <Architecture... Listed, typename Function>
            constexpr auto else_if_architecture_is(Function function) const
            {
                return go_on<is_one_of_v<Listed...>>(function);
            }

            /// @brief Calls @p function for the first condition of the chain that holds.
            template <ArchitectureCategory... Listed, typename Function>
            constexpr auto else_if_architecture_is(Function function) const
            {
                return go_on<is_in_one_of_v<Listed...>>(function);
            }

            /// @brief Calls @p function for the first condition of the chain that holds.
            template <Architecture Bound, typename Function>
            constexpr auto else_if_architecture_is_lt(Function function) const
            {
                return go_on<is_below_v<Bound>>(function);
            }

            /// @brief Calls @p function for the first condition of the chain that holds.
            template <Architecture Bound, typename Function>
            constexpr auto else_if_architecture_is_le(Function function) const
            {
                return go_on < is_below_v<Bound> || is_one_of_v < Bound >> (function);
            }

            /// @brief Calls @p function for the first condition of the chain that holds.
            template <Architecture Bound, typename Function>
            constexpr auto else_if_architecture_is_gt(Function function) const
            {
                return go_on<is_above_v<Bound>>(function);
            }

            /// @brief Calls @p function for the first condition of the chain that holds.
            template <Architecture Bound, typename Function>
            constexpr auto else_if_architecture_is_ge(Function function) const
            {
                return go_on < is_above_v<Bound> || is_one_of_v < Bound >> (function);
            }

            /// @brief Calls @p function for the first condition of the chain that holds.
            template <Architecture First, Architecture Last, typename Function>
            constexpr auto else_if_architecture_is_between(Function function) const
            {
                return go_on<IsBetween<First, Last>::value>(function);
            }

        private:
            /// @brief Calls @p function when @p Holds is the first that is true.
            template <bool Holds, typename Function>
            static constexpr auto go_on([[maybe_unused]] Function& function)
            {
                if constexpr (Holds && !IsDecided)
                {
                    function();
                }
                return ArchitectureChain<IsDecided || Holds>();
            }
    };

    /// @brief Starts a chain.
    using NewArchitectureChain = ArchitectureChain<false>;
} // namespace SushiSYCL::Extension

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Calls @p function in the kernels of @p Listed.
            template <architecture... Listed, typename Function>
            constexpr auto if_architecture_is(Function function)
            {
                return SushiSYCL::Extension::NewArchitectureChain()
                    .template else_if_architecture_is<Listed...>(function);
            }

            /// @brief Calls @p function in the kernels of the members of @p Listed.
            template <arch_category... Listed, typename Function>
            constexpr auto if_architecture_is(Function function)
            {
                return SushiSYCL::Extension::NewArchitectureChain()
                    .template else_if_architecture_is<Listed...>(function);
            }

            /// @brief Calls @p function in the kernels of the relatives older than @p Bound.
            template <architecture Bound, typename Function>
            constexpr auto if_architecture_is_lt(Function function)
            {
                return SushiSYCL::Extension::NewArchitectureChain()
                    .template else_if_architecture_is_lt<Bound>(function);
            }

            /// @brief Calls @p function in the kernels of @p Bound and its older relatives.
            template <architecture Bound, typename Function>
            constexpr auto if_architecture_is_le(Function function)
            {
                return SushiSYCL::Extension::NewArchitectureChain()
                    .template else_if_architecture_is_le<Bound>(function);
            }

            /// @brief Calls @p function in the kernels of the relatives newer than @p Bound.
            template <architecture Bound, typename Function>
            constexpr auto if_architecture_is_gt(Function function)
            {
                return SushiSYCL::Extension::NewArchitectureChain()
                    .template else_if_architecture_is_gt<Bound>(function);
            }

            /// @brief Calls @p function in the kernels of @p Bound and its newer relatives.
            template <architecture Bound, typename Function>
            constexpr auto if_architecture_is_ge(Function function)
            {
                return SushiSYCL::Extension::NewArchitectureChain()
                    .template else_if_architecture_is_ge<Bound>(function);
            }

            /// @brief Calls @p function in the kernels of @p First to @p Last of one family.
            template <architecture First, architecture Last, typename Function>
            constexpr auto if_architecture_is_between(Function function)
            {
                return SushiSYCL::Extension::NewArchitectureChain()
                    .template else_if_architecture_is_between<First, Last>(function);
            }
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
