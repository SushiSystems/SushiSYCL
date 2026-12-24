/**************************************************************************/
/* loaded_functions.hpp                                                   */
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
 * @file loaded_functions.hpp
 * @brief Declares the table of functions a library was loaded for.
 * @author Mustafa Garip
 * @see modules/foundation/dynamic_library/README.md
 */

#pragma once

#include <memory>
#include <string>
#include <utility>

#include <SushiSYCL/dynamic_library/dynamic_library.hpp>

namespace SushiSYCL
{
    /// @brief Holds the functions of a library, or why there are none.
    /// @tparam Table Is a structure of `NamedFunction`s.
    template <typename Table>
    struct LoadedFunctions
    {
            std::shared_ptr<const Table> table; /**< Keeps the library loaded; null without one. */
            std::string problem;                /**< Says why there is none. */
    };

    /**
     * @brief Returns the functions of @p library, which stays loaded as long as anyone has them.
     *
     * @param name Names the library to the reader of a problem.
     * @param fill Fills a `Table&` from a `const DynamicLibrary&` and returns the name of a missing
     *        function, or null.
     */
    template <typename Table, typename Fill>
    [[nodiscard]] LoadedFunctions<Table> load_functions(DynamicLibrary library,
                                                        const std::string& name, Fill&& fill)
    {
        struct LibraryWithTable
        {
                DynamicLibrary library; /**< Is the library. */
                Table table;            /**< Holds its functions. */
        };

        const auto loaded =
            std::make_shared<LibraryWithTable>(LibraryWithTable{std::move(library), {}});
        const char* const missing = fill(loaded->table, std::as_const(loaded->library));
        if (missing != nullptr)
        {
            return {nullptr, name + " has no function " + missing};
        }
        return {std::shared_ptr<const Table>(loaded, &loaded->table), {}};
    }
} // namespace SushiSYCL
