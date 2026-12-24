/**************************************************************************/
/* kernel_registration.hpp                                                */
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
 * @file kernel_registration.hpp
 * @brief Declares the object that ties a kernel's name to the binary it is part of.
 * @author Mustafa Garip
 * @see modules/api/kernel_bundles/README.md
 */

#pragma once

#include <SushiSYCL/kernel_slots/named_kernel.hpp>
#include <SushiSYCL/version/export.hpp>

namespace SushiSYCL::Api
{
    /// @brief Keeps a kernel in the runtime's list while the binary that launches it is loaded.
    class KernelRegistration final
    {
        public:
            /// @brief Adds @p kernel to the list.
            SUSHISYCL_API explicit KernelRegistration(const Runtime::NamedKernel& kernel) noexcept;

            KernelRegistration(const KernelRegistration&) = delete;
            KernelRegistration& operator=(const KernelRegistration&) = delete;
            KernelRegistration(KernelRegistration&&) = delete;
            KernelRegistration& operator=(KernelRegistration&&) = delete;

            /// @brief Takes the kernel off the list.
            SUSHISYCL_API ~KernelRegistration();

        private:
            Runtime::NamedKernel kernel_;
    };
} // namespace SushiSYCL::Api
