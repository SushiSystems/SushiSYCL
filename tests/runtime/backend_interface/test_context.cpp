/**************************************************************************/
/* test_context.cpp                                                       */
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
 * @file test_context.cpp
 * @brief Tests that a context hands out the features it has and null for the others.
 * @author Mustafa Garip
 * @see tests/runtime/backend_interface/README.md
 */

#include <SushiSYCL/backend_interface/context.hpp>

#include <gtest/gtest.h>

#include <exception>
#include <memory>
#include <string_view>

using namespace SushiSYCL;
using namespace SushiSYCL::Runtime;

namespace
{
    /// @brief Is a feature the context below has.
    class PresentCapability
    {
        public:
            static constexpr std::string_view K_CAPABILITY_NAME = "present";

            virtual ~PresentCapability() = default;

            /// @brief Returns 7.
            [[nodiscard]] virtual int answer() const = 0;
    };

    /// @brief Is a feature the context below lacks.
    class AbsentCapability
    {
        public:
            static constexpr std::string_view K_CAPABILITY_NAME = "absent";

            virtual ~AbsentCapability() = default;
    };

    /// @brief Has one feature and does no work.
    class CapableContext final : public Context, public PresentCapability
    {
        public:
            Result<std::unique_ptr<Stream>> create_stream() override
            {
                return Status::Unsupported;
            }

            Result<std::unique_ptr<Marker>> create_marker(MarkerTiming /*timing*/) override
            {
                return Status::Unsupported;
            }

            Memory& memory() noexcept override
            {
                std::terminate();
            }

            KernelLoader& kernels() noexcept override
            {
                std::terminate();
            }

            [[nodiscard]] int answer() const override
            {
                return 7;
            }

        private:
            void* find_capability(std::string_view name) noexcept override
            {
                return name == PresentCapability::K_CAPABILITY_NAME
                           ? static_cast<PresentCapability*>(this)
                           : nullptr;
            }
    };
} // namespace

TEST(Small_Context, HandsOutAFeatureItHas)
{
    CapableContext context;
    const auto* const capability = context.capability<PresentCapability>();
    ASSERT_NE(capability, nullptr);
    EXPECT_EQ(capability->answer(), 7);
}

TEST(Small_Context, GivesNullForAFeatureItLacks)
{
    CapableContext context;
    EXPECT_EQ(context.capability<AbsentCapability>(), nullptr);
}
