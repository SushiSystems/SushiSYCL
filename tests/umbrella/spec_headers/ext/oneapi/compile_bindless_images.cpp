/**************************************************************************/
/* compile_bindless_images.cpp                                            */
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
 * @file compile_bindless_images.cpp
 * @brief Checks that the path of the extension declares memory and semaphore sharing.
 * @author Mustafa Garip
 * @see tests/umbrella/spec_headers/README.md
 */

#include <sycl/ext/oneapi/bindless_images.hpp>

namespace experimental = sycl::ext::oneapi::experimental;

/// @brief Uses 4096 bytes of another interface between a wait and a signal.
void fill_shared(sycl::queue& queue, void* handle, experimental::external_semaphore semaphore)
{
    const experimental::external_mem memory = experimental::import_external_memory(
        experimental::external_mem_descriptor<experimental::resource_win32_handle>{
            {handle}, experimental::external_mem_handle_type::win32_nt_handle, 4096},
        queue);
    void* const address = experimental::map_external_linear_memory(memory, 0, 4096, queue);
    queue.ext_oneapi_wait_external_semaphore(semaphore, 1);
    queue.memset(address, 0, 4096);
    queue.ext_oneapi_signal_external_semaphore(semaphore, 2).wait();
    experimental::unmap_external_linear_memory(address, queue);
    experimental::release_external_memory(memory, queue);
}
