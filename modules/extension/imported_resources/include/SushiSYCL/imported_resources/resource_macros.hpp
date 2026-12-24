/**************************************************************************/
/* resource_macros.hpp                                                    */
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
 * @file resource_macros.hpp
 * @brief Defines the macros that say which objects of another interface a program can import.
 * @author Mustafa Garip
 * @see modules/extension/imported_resources/README.md
 */

#pragma once

/// @brief Says that memory of another interface can be used as USM.
#define SUSHISYCL_EXT_EXTERNAL_MEMORY 1

/// @brief Says that queues can take turns with another interface through its semaphores.
#define SUSHISYCL_EXT_EXTERNAL_SEMAPHORE 1
