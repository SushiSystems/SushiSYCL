/**************************************************************************/
/* kernel_names.cpp                                                       */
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
 * @file kernel_names.cpp
 * @brief Finds a kernel by the type that names it.
 * @author Mustafa Garip
 * @see modules/runtime/kernel_registry/README.md
 */

#include <SushiSYCL/kernel_registry/kernel_names.hpp>

#include <algorithm>
#include <iterator>
#include <new>

#include <SushiSYCL/kernel_slots/kernel_slot.hpp>
#include <SushiSYCL/kernel_slots/named_kernel.hpp>

namespace SushiSYCL::Runtime
{
    Status KernelNames::add(const NamedKernel& kernel) noexcept
    {
        try
        {
            const std::scoped_lock lock(mutex_);
            kernels_.push_back(&kernel);
            return Status::Ok;
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
    }

    void KernelNames::remove(const NamedKernel& kernel) noexcept
    {
        const std::scoped_lock lock(mutex_);
        // A binary ends its objects in reverse, so the last entry is the likely one.
        const auto found = std::find(kernels_.rbegin(), kernels_.rend(), &kernel);
        if (found != kernels_.rend())
        {
            kernels_.erase(std::next(found).base());
        }
    }

    Result<const NamedKernel*> KernelNames::find(std::string_view type_name,
                                                 const void* source) const
    {
        const NamedKernel* elsewhere = nullptr;
        const std::scoped_lock lock(mutex_);
        for (const NamedKernel* const kernel : kernels_)
        {
            if (kernel->type_name != type_name)
            {
                continue;
            }
            if (kernel->slot->source == source)
            {
                return kernel;
            }
            if (elsewhere == nullptr)
            {
                elsewhere = kernel;
            }
        }
        if (elsewhere == nullptr)
        {
            return Status::Unsupported;
        }
        return elsewhere;
    }

    std::vector<const NamedKernel*> KernelNames::all() const
    {
        const std::scoped_lock lock(mutex_);
        return kernels_;
    }
} // namespace SushiSYCL::Runtime
