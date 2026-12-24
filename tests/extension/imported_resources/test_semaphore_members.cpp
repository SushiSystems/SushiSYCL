/**************************************************************************/
/* test_semaphore_members.cpp                                             */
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
 * @file test_semaphore_members.cpp
 * @brief Tests what the members for external semaphores check before they give a command.
 * @author Mustafa Garip
 * @see tests/extension/imported_resources/README.md
 */

#include <SushiSYCL/imported_resources/semaphore_members.hpp>

#include <gtest/gtest.h>

#include <vector>

#include "extension/thrown_code.hpp"

using namespace sycl::ext::oneapi::experimental;
using SushiSYCL::Api::SemaphoreAction;
using SushiSYCL::Api::SemaphoreUse;
using SushiSYCL::Api::use_of;

namespace
{
    constexpr external_semaphore K_BINARY{5, external_semaphore_handle_type::win32_nt_handle};
    constexpr external_semaphore K_TIMELINE{6, external_semaphore_handle_type::timeline_fd};
} // namespace

TEST(Small_SemaphoreMembers, HandOverTheSemaphoreAndItsValue)
{
    const SemaphoreUse wait = use_of(SemaphoreAction::Wait, K_BINARY);
    EXPECT_EQ(wait.action, SemaphoreAction::Wait);
    EXPECT_EQ(wait.semaphore, 5U);
    const SemaphoreUse signal = use_of(SemaphoreAction::Signal, K_TIMELINE, 9);
    EXPECT_EQ(signal.action, SemaphoreAction::Signal);
    EXPECT_EQ(signal.semaphore, 6U);
    EXPECT_EQ(signal.value, 9U);
}

TEST(Small_SemaphoreMembers, RefuseAValueWhereNoneBelongsAndNoneWhereOneDoes)
{
    EXPECT_EQ(thrown_code(
                  []
                  {
                      static_cast<void>(use_of(SemaphoreAction::Wait, K_TIMELINE));
                  }),
              sycl::errc::invalid);
    EXPECT_EQ(thrown_code(
                  []
                  {
                      static_cast<void>(use_of(SemaphoreAction::Signal, K_BINARY, 1));
                  }),
              sycl::errc::invalid);
}

TEST(Medium_SemaphoreMembers, RefuseAnOutOfOrderQueue)
{
    sycl::queue queue(sycl::cpu_selector_v);
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      queue.ext_oneapi_wait_external_semaphore(K_BINARY);
                  }),
              sycl::errc::invalid);
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      queue.ext_oneapi_signal_external_semaphore(K_TIMELINE, 1);
                  }),
              sycl::errc::invalid);
}

TEST(Medium_SemaphoreMembers, ReachTheDeviceFromAQueueAndACommandGroup)
{
    sycl::queue queue(sycl::cpu_selector_v, sycl::property::queue::in_order{});
    const sycl::event earlier;
    const std::vector<sycl::event> list{earlier};
    const auto refused = sycl::errc::feature_not_supported;
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      queue.ext_oneapi_wait_external_semaphore(K_BINARY);
                  }),
              refused);
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      queue.ext_oneapi_wait_external_semaphore(K_BINARY, earlier);
                  }),
              refused);
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      queue.ext_oneapi_wait_external_semaphore(K_TIMELINE, 1, list);
                  }),
              refused);
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      queue.ext_oneapi_signal_external_semaphore(K_BINARY, list);
                  }),
              refused);
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      queue.ext_oneapi_signal_external_semaphore(K_TIMELINE, 2, earlier);
                  }),
              refused);
    EXPECT_EQ(thrown_code(
                  [&]
                  {
                      queue.submit(
                          [](sycl::handler& group)
                          {
                              group.ext_oneapi_signal_external_semaphore(K_BINARY);
                          });
                  }),
              refused);
}
