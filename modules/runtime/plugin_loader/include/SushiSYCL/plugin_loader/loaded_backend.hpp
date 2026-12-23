/**************************************************************************/
/* loaded_backend.hpp                                                     */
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
 * @file loaded_backend.hpp
 * @brief Declares a backend together with the library its code lives in.
 * @author Mustafa Garip
 * @see modules/runtime/plugin_loader/README.md
 */

#pragma once

#include <memory>
#include <optional>
#include <utility>

#include <SushiSYCL/backend_interface/backend.hpp>
#include <SushiSYCL/dynamic_library/dynamic_library.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Holds a backend and keeps its library loaded until the backend is gone.
    class LoadedBackend final
    {
        public:
            /// @brief Holds @p backend, whose code lives in the program itself.
            explicit LoadedBackend(std::unique_ptr<Backend> backend) noexcept
                : backend_(std::move(backend))
            {
            }

            /// @brief Holds @p backend, whose code lives in @p library.
            LoadedBackend(DynamicLibrary library, std::unique_ptr<Backend> backend) noexcept
                : library_(std::move(library)), backend_(std::move(backend))
            {
            }

            LoadedBackend(LoadedBackend&&) noexcept = default;
            LoadedBackend& operator=(LoadedBackend&&) = delete;
            LoadedBackend(const LoadedBackend&) = delete;
            LoadedBackend& operator=(const LoadedBackend&) = delete;
            ~LoadedBackend() = default;

            /// @brief Returns the backend.
            [[nodiscard]] Backend& backend() const noexcept
            {
                return *backend_;
            }

        private:
            // Members end in reverse order, so the backend goes before the library.
            std::optional<DynamicLibrary> library_;
            std::unique_ptr<Backend> backend_;
    };
} // namespace SushiSYCL::Runtime
