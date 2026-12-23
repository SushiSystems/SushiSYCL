/**************************************************************************/
/* named_backend.hpp                                                      */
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
 * @file named_backend.hpp
 * @brief Defines a backend that has a name and no platform.
 * @author Mustafa Garip
 * @see tests/runtime/plugin_loader/README.md
 */

#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

#include <SushiSYCL/backend_interface/backend.hpp>

/// @brief Answers to the name it is given and finds nothing.
class NamedBackend final : public SushiSYCL::Runtime::Backend
{
    public:
        /// @brief Answers to @p name, a string literal.
        explicit NamedBackend(std::string_view name) noexcept : name_(name)
        {
        }

        [[nodiscard]] std::string_view name() const noexcept override
        {
            return name_;
        }

        [[nodiscard]] std::uint32_t number() const noexcept override
        {
            return 1;
        }

        [[nodiscard]] std::vector<SushiSYCL::Runtime::Platform> find_platforms() override
        {
            return {};
        }

    private:
        std::string_view name_;
};
