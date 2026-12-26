/**************************************************************************/
/* dynamic_library.hpp                                                    */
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
 * @file dynamic_library.hpp
 * @brief Declares a shared library loaded while the program runs.
 * @author Mustafa Garip
 * @see modules/foundation/dynamic_library/README.md
 */

#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace SushiSYCL
{
    struct OpenedLibrary;

    /// @brief Holds one reference on a loaded shared library and gives it back at its end.
    class DynamicLibrary final
    {
        public:
            /**
             * @brief Loads a shared library and resolves everything it needs.
             *
             * What a library at an absolute path needs is looked for beside it too. A bare file
             * name is looked for where the system keeps its libraries, never in the current folder.
             *
             * @pre @p file is an absolute path or a bare file name.
             */
            [[nodiscard]] static OpenedLibrary open(const std::filesystem::path& file);

            DynamicLibrary(DynamicLibrary&& other) noexcept;
            DynamicLibrary& operator=(DynamicLibrary&& other) noexcept;
            DynamicLibrary(const DynamicLibrary&) = delete;
            DynamicLibrary& operator=(const DynamicLibrary&) = delete;
            ~DynamicLibrary();

            /// @brief Returns the address of the exported symbol @p name, or null without one.
            [[nodiscard]] void* symbol(const char* name) const noexcept;

            /// @brief Never gives the reference back, so the library stays until the process ends.
            void keep_loaded() && noexcept
            {
                handle_ = nullptr;
            }

        private:
            /// @brief Takes over @p handle, a reference the system gave.
            explicit DynamicLibrary(void* handle) noexcept;

            void* handle_;
    };

    /// @brief Holds a loaded library, or the system's reason for not loading it.
    struct OpenedLibrary
    {
            std::optional<DynamicLibrary> library; /**< Is empty when the load failed. */
            std::string problem;                   /**< Says why it failed. */
    };
} // namespace SushiSYCL
