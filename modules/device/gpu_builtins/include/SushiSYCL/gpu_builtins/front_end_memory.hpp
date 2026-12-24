/**************************************************************************/
/* front_end_memory.hpp                                                   */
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
 * @file front_end_memory.hpp
 * @brief Declares how a GPU's kernels reach the local memory of their work-group.
 * @author Mustafa Garip
 * @see modules/device/gpu_builtins/README.md
 */

#pragma once

#include <cstddef>

#if defined(__SYCL_DEVICE_ONLY__)
/// @brief Is replaced by the front end with an array of the kernel's own, one per call.
/// @pre Both arguments are constants once the call is inlined into the kernel.
extern "C" __attribute__((sycl_device, opencl_local)) unsigned char*
__sycl_allocateLocalMemory(decltype(sizeof(0)) size, decltype(sizeof(0)) alignment);

/// @brief Is replaced by the front end with the local memory the launch sizes.
extern "C" __attribute__((sycl_device, opencl_local)) unsigned char*
__sycl_dynamicLocalMemoryPlaceholder();

namespace SushiSYCL::GpuBuiltins
{
    /// @brief Gives a work-group memory through the front end, which lowers both calls for each GPU.
    struct FrontEndMemory
    {
            /// @brief Returns the memory the launch asked for, one block per work-group.
            [[nodiscard, gnu::always_inline]] static void* dynamic_local_base() noexcept
            {
                return __sycl_dynamicLocalMemoryPlaceholder();
            }

            /// @brief Returns @p Size bytes the work-group shares, new ones for every call.
            template <std::size_t Size, std::size_t Alignment>
            [[nodiscard, gnu::always_inline]] static void* static_local()
            {
                return __sycl_allocateLocalMemory(Size, Alignment);
            }
    };
} // namespace SushiSYCL::GpuBuiltins
#endif
