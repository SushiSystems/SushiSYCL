/**************************************************************************/
/* compile_call_kernel.cpp                                                */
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
 * @file compile_call_kernel.cpp
 * @brief Checks at compile time how a kernel is called with its work-item.
 * @author Mustafa Garip
 * @see tests/direct/commands/README.md
 */

#include <SushiSYCL/commands/call_kernel.hpp>

namespace CallKernelChecks
{
    /// @brief Takes a work-item that cannot be copied and stores its number.
    struct StoreNumber
    {
            /// @brief Is a work-item with a number.
            struct Item
            {
                    explicit constexpr Item(int value) : number(value)
                    {
                    }

                    Item(const Item&) = delete;
                    Item& operator=(const Item&) = delete;

                    int number;
            };

            int* stored;

            constexpr void operator()(Item&& item) const
            {
                *stored = item.number;
            }

            constexpr void operator()() const
            {
                *stored = -1;
            }
    };

    /// @brief Returns what a kernel stores that is called with an item, or with none.
    constexpr int stored_by(bool has_item)
    {
        int stored = 0;
        if (has_item)
        {
            SushiSYCL::call_kernel(StoreNumber{&stored}, StoreNumber::Item(7));
        }
        else
        {
            SushiSYCL::call_kernel(StoreNumber{&stored});
        }
        return stored;
    }
} // namespace CallKernelChecks

static_assert(CallKernelChecks::stored_by(true) == 7);
static_assert(CallKernelChecks::stored_by(false) == -1);
