/**************************************************************************/
/* test_external_semaphore_functions.cpp                                  */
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
 * @file test_external_semaphore_functions.cpp
 * @brief Tests what the functions for external semaphores refuse on the host.
 * @author Mustafa Garip
 * @see tests/extension/imported_resources/README.md
 */

#include <SushiSYCL/imported_resources/external_semaphore_functions.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/imported_resources/resource_handles.hpp>

#include "extension/thrown_code.hpp"

using namespace sycl::ext::oneapi::experimental;

static_assert(SUSHISYCL_EXT_EXTERNAL_SEMAPHORE == 1);

TEST(Medium_ExternalSemaphoreFunctions, RefuseTheHost)
{
    const sycl::queue queue(sycl::cpu_selector_v);
    const external_semaphore_descriptor<resource_fd> description{
        {3}, external_semaphore_handle_type::timeline_fd};
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      static_cast<void>(import_external_semaphore(description, queue));
                  }),
              sycl::errc::feature_not_supported);
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      release_external_semaphore(external_semaphore{}, queue);
                  }),
              sycl::errc::feature_not_supported);
}

TEST(Medium_ExternalSemaphoreFunctions, RefuseATypeThatDoesNotFitTheResource)
{
    const sycl::queue queue(sycl::cpu_selector_v);
    const external_semaphore_descriptor<resource_win32_handle> description{
        {nullptr}, external_semaphore_handle_type::timeline_fd};
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      static_cast<void>(import_external_semaphore(description, queue));
                  }),
              sycl::errc::invalid);
}
