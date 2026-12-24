/**************************************************************************/
/* kernel_names.hpp                                                       */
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
 * @file kernel_names.hpp
 * @brief Declares the list that finds a kernel by the type that names it.
 * @author Mustafa Garip
 * @see modules/runtime/kernel_registry/README.md
 */

#pragma once

#include <mutex>
#include <string_view>
#include <vector>

#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    struct NamedKernel;

    /// @brief Lists the kernels of the loaded binaries; any thread may call it.
    class KernelNames final
    {
        public:
            /// @brief Adds @p kernel, which stays where it is until `remove`.
            /// @return `Status::OutOfHostMemory` without memory for the entry.
            Status add(const NamedKernel& kernel) noexcept;

            /// @brief Takes @p kernel off the list; one nobody added is ignored.
            void remove(const NamedKernel& kernel) noexcept;

            /**
             * @brief Returns a kernel named by the type @p type_name, one of @p source before others.
             *
             * Two sources may name different kernels alike in their unnamed namespaces.
             *
             * @return `Status::Unsupported` when no loaded binary has one.
             */
            [[nodiscard]] Result<const NamedKernel*> find(std::string_view type_name,
                                                          const void* source) const;

            /// @brief Returns every kernel, in the order of their arrival.
            [[nodiscard]] std::vector<const NamedKernel*> all() const;

        private:
            mutable std::mutex mutex_;
            std::vector<const NamedKernel*> kernels_;
    };
} // namespace SushiSYCL::Runtime
