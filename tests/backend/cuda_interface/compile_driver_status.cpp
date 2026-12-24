/**************************************************************************/
/* compile_driver_status.cpp                                              */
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
 * @file compile_driver_status.cpp
 * @brief Checks at compile time what the numbers of the drivers' errors mean.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/driver_status.hpp>

using SushiSYCL::Status;
using SushiSYCL::CudaInterface::driver_status;

static_assert(driver_status(0) == Status::Ok);
static_assert(driver_status(2) == Status::OutOfDeviceMemory, "CUDA_ERROR_OUT_OF_MEMORY");
static_assert(driver_status(209) == Status::Unsupported, "CUDA_ERROR_NO_BINARY_FOR_GPU");
static_assert(driver_status(700) == Status::KernelFault, "CUDA_ERROR_ILLEGAL_ADDRESS");
static_assert(driver_status(702) == Status::DeviceLost, "CUDA_ERROR_LAUNCH_TIMEOUT");
static_assert(driver_status(720) == Status::InvalidGroupSize,
              "CUDA_ERROR_COOPERATIVE_LAUNCH_TOO_LARGE");
static_assert(driver_status(999) == Status::BackendFailure, "CUDA_ERROR_UNKNOWN");
