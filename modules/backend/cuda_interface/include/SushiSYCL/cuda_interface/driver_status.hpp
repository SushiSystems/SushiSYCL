/**************************************************************************/
/* driver_status.hpp                                                      */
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
 * @file driver_status.hpp
 * @brief Reads the error numbers CUDA and HIP share.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::CudaInterface
{
    /**
     * @brief Returns what the error number @p code of a driver means.
     *
     * HIP gives an error the number CUDA gave it. A number neither documents is a
     * `Status::BackendFailure`.
     */
    [[nodiscard]] constexpr Status driver_status(int code) noexcept
    {
        switch (code)
        {
            case 0: return Status::Ok;
            // Out of memory.
            case 2: return Status::OutOfDeviceMemory;
            // The device is taken, or there is none.
            case 46:
            case 100: return Status::NoDevice;
            // The code is damaged, for another GPU, or newer than the driver.
            case 200:
            case 209:
            case 218:
            case 221:
            case 222:
            case 300:
            // The module has no such symbol.
            case 500:
            // The device does not offer the operation.
            case 801: return Status::Unsupported;
            // A memory cell is damaged, the time limit ended a kernel, or the context is gone.
            case 214:
            case 702:
            case 709: return Status::DeviceLost;
            // More groups wait for each other than the device runs at once.
            case 720: return Status::InvalidGroupSize;
            // A kernel read a wrong address, failed an assertion or ran a wrong instruction.
            case 700:
            case 710:
            case 714:
            case 715:
            case 716:
            case 717:
            case 718:
            case 719: return Status::KernelFault;
            default: return Status::BackendFailure;
        }
    }

    /// @brief Is the number of a driver's answer that the work has not ended yet.
    inline constexpr int K_NOT_READY = 600;

    /// @brief Is the number of the error that a kernel ran past the system's time limit.
    inline constexpr int K_LAUNCH_TIMEOUT = 702;
} // namespace SushiSYCL::CudaInterface
