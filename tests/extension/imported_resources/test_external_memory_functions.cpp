/**************************************************************************/
/* test_external_memory_functions.cpp                                     */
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
 * @file test_external_memory_functions.cpp
 * @brief Tests what the functions for external memory refuse on the host.
 * @author Mustafa Garip
 * @see tests/extension/imported_resources/README.md
 */

#include <SushiSYCL/imported_resources/external_memory_functions.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/imported_resources/resource_handles.hpp>

#include "extension/thrown_code.hpp"

using namespace sycl::ext::oneapi::experimental;

static_assert(SUSHISYCL_EXT_EXTERNAL_MEMORY == 1);

namespace
{
    /// @brief Returns the CPU, which takes no memory of another interface.
    sycl::device cpu()
    {
        return sycl::device(sycl::cpu_selector_v);
    }

    /// @brief Returns the code the import of @p size bytes by a handle of @p type throws.
    sycl::errc import_code(external_mem_handle_type type, std::size_t size)
    {
        return thrown_code(
            [=]
            {
                const sycl::queue queue(cpu());
                static_cast<void>(import_external_memory(
                    external_mem_descriptor<resource_fd>{{3}, type, size}, queue));
            });
    }
} // namespace

TEST(Medium_ExternalMemoryFunctions, SayThatTheHostTakesNoHandle)
{
    EXPECT_FALSE(supports_importing_handle_type(external_mem_handle_type::opaque_fd, cpu()));
    EXPECT_FALSE(supports_importing_handle_type(external_mem_handle_type::win32_nt_handle, cpu()));
    EXPECT_EQ(import_code(external_mem_handle_type::opaque_fd, 64),
              sycl::errc::feature_not_supported);
}

TEST(Medium_ExternalMemoryFunctions, RefuseAWrongHandleTypeAndNoBytes)
{
    EXPECT_EQ(import_code(external_mem_handle_type::win32_nt_handle, 64), sycl::errc::invalid);
    EXPECT_EQ(import_code(external_mem_handle_type::opaque_fd, 0), sycl::errc::invalid);
    EXPECT_EQ(thrown_code(
                  []
                  {
                      const sycl::queue queue(cpu());
                      static_cast<void>(map_external_linear_memory(external_mem{}, 0, 0, queue));
                  }),
              sycl::errc::invalid);
}

TEST(Medium_ExternalMemoryFunctions, RefuseTheOtherCallsOnTheHostToo)
{
    const sycl::queue queue(cpu());
    int number = 0;
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      static_cast<void>(map_external_linear_memory(external_mem{}, 0, 4, queue));
                  }),
              sycl::errc::feature_not_supported);
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      unmap_external_linear_memory(&number, queue);
                  }),
              sycl::errc::feature_not_supported);
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      release_external_memory(external_mem{}, queue);
                  }),
              sycl::errc::feature_not_supported);
}
