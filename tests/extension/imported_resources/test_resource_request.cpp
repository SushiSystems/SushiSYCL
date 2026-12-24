/**************************************************************************/
/* test_resource_request.cpp                                              */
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
 * @file test_resource_request.cpp
 * @brief Tests how a program's resource becomes a request.
 * @author Mustafa Garip
 * @see tests/extension/imported_resources/README.md
 */

#include <SushiSYCL/imported_resources/resource_request.hpp>

#include <gtest/gtest.h>

#include "extension/thrown_code.hpp"

using namespace sycl::ext::oneapi::experimental;
using SushiSYCL::Api::request_of;
using SushiSYCL::Api::ResourceRequest;

TEST(Small_ResourceRequest, HoldsTheOneNameOfTheResource)
{
    int object = 0;
    const ResourceRequest file = request_of(resource_fd{4}, external_mem_handle_type::dma_buf);
    EXPECT_EQ(file.kind, 3U);
    EXPECT_EQ(file.file_descriptor, 4);
    EXPECT_EQ(file.handle, nullptr);
    const ResourceRequest handle = request_of(
        resource_win32_handle{&object}, external_semaphore_handle_type::timeline_win32_nt_handle);
    EXPECT_EQ(handle.kind, 4U);
    EXPECT_EQ(handle.handle, &object);
    EXPECT_EQ(handle.file_descriptor, -1);
    const ResourceRequest name =
        request_of(resource_win32_name{L"image"}, external_mem_handle_type::win32_nt_handle);
    EXPECT_EQ(name.kind, 1U);
    EXPECT_NE(name.name, nullptr);
    EXPECT_EQ(name.handle, nullptr);
}

TEST(Small_ResourceRequest, RefusesATypeThatDoesNotFitTheResource)
{
    EXPECT_EQ(thrown_code(
                  []
                  {
                      static_cast<void>(
                          request_of(resource_fd{4}, external_mem_handle_type::win32_nt_handle));
                  }),
              sycl::errc::invalid);
    EXPECT_EQ(thrown_code(
                  []
                  {
                      static_cast<void>(request_of(resource_win32_handle{nullptr},
                                                   external_semaphore_handle_type::timeline_fd));
                  }),
              sycl::errc::invalid);
    EXPECT_EQ(thrown_code(
                  []
                  {
                      static_cast<void>(request_of(resource_win32_name{nullptr},
                                                   external_mem_handle_type::opaque_fd));
                  }),
              sycl::errc::invalid);
}
