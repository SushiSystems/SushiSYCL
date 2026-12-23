/**************************************************************************/
/* held_launch.cpp                                                        */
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
 * @file held_launch.cpp
 * @brief Implements a launch that owns its kernel object.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include <SushiSYCL/submission/held_launch.hpp>

#include <cstring>

namespace SushiSYCL::Runtime
{
    HeldLaunch::HeldLaunch(const KernelLaunch& launch)
        : launch_(launch),
          argument_(static_cast<std::byte*>(::operator new[](
                        launch.argument_size, std::align_val_t{launch.argument_alignment})),
                    FreeAligned{std::align_val_t{launch.argument_alignment}})
    {
        if (launch.argument_size != 0)
        {
            std::memcpy(argument_.get(), launch.argument, launch.argument_size);
        }
        launch_.argument = argument_.get();
    }

    Status HeldLaunch::run(Stream& stream) const
    {
        return stream.launch(launch_);
    }
} // namespace SushiSYCL::Runtime
