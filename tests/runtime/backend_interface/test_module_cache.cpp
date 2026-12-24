/**************************************************************************/
/* test_module_cache.cpp                                                  */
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
 * @file test_module_cache.cpp
 * @brief Tests which image a backend that runs images alone takes.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#include <SushiSYCL/backend_interface/module_cache.hpp>

#include <gtest/gtest.h>

#include <array>
#include <string_view>
#include <vector>

using SushiSYCL::Result;
using SushiSYCL::Status;
using SushiSYCL::DeviceImage::Image;
using namespace SushiSYCL::Runtime;

namespace
{
    /// @brief Answers for one image as a test says and for the others that it has no code.
    class OneImageCache final : public ModuleCache
    {
        public:
            /// @brief Answers @p answer for @p image.
            OneImageCache(const Image& image, Result<KernelHandle> answer)
                : image_(&image), answer_(answer)
            {
            }

            Result<KernelHandle> find_kernel(const Image& image, std::string_view name) override
            {
                asked_.push_back(&image);
                return &image == image_ && name == "fill" ? answer_ : Status::Unsupported;
            }

            Result<KernelFacts> describe(KernelHandle /*kernel*/) override
            {
                return KernelFacts{};
            }

            void release(const Image& /*image*/) noexcept override
            {
            }

            /// @brief Returns the images it was asked for, in order.
            [[nodiscard]] const std::vector<const Image*>& asked() const noexcept
            {
                return asked_;
            }

        private:
            const Image* image_;
            Result<KernelHandle> answer_;
            std::vector<const Image*> asked_;
    };

    const std::array<Image, 3> K_IMAGES{};
    const std::array<const Image*, 3> K_CANDIDATES{&K_IMAGES[0], &K_IMAGES[1], &K_IMAGES[2]};
} // namespace

TEST(Small_ModuleCache, TakesTheFirstImageWithCodeForTheDevice)
{
    const int code = 0;
    OneImageCache cache(K_IMAGES[1], static_cast<KernelHandle>(&code));
    EXPECT_EQ(cache.load({"fill", nullptr, K_CANDIDATES}).value(), &code);
    EXPECT_EQ(cache.asked(), (std::vector<const Image*>{&K_IMAGES[0], &K_IMAGES[1]}));
}

TEST(Small_ModuleCache, StopsAtAnImageThatFailsToLoad)
{
    OneImageCache cache(K_IMAGES[0], Status::OutOfDeviceMemory);
    EXPECT_EQ(cache.load({"fill", nullptr, K_CANDIDATES}).status(), Status::OutOfDeviceMemory);
    EXPECT_EQ(cache.asked().size(), 1U);
}

TEST(Small_ModuleCache, FindsNothingWithoutAnImage)
{
    OneImageCache cache(K_IMAGES[0], Status::Unsupported);
    EXPECT_EQ(cache.load({"fill", nullptr, {}}).status(), Status::Unsupported);
    EXPECT_TRUE(cache.asked().empty());
}
