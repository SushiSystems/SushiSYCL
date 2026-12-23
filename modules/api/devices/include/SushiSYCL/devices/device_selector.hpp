/**************************************************************************/
/* device_selector.hpp                                                    */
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
 * @file device_selector.hpp
 * @brief Declares the selectors SYCL has ready.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <type_traits>
#include <vector>

#include <SushiSYCL/devices/aspect.hpp>
#include <SushiSYCL/devices/device.hpp>

namespace SushiSYCL::Api
{
    /// @brief Accepts the default device alone.
    struct DefaultSelector
    {
            /// @brief Rates @p device.
            int operator()(const sycl::device& device) const
            {
                return device == sycl::device() ? 1 : -1;
            }
    };

    /// @brief Accepts the devices with the aspect @p Wanted.
    template <sycl::aspect Wanted>
    struct KindSelector
    {
            /// @brief Rates @p device.
            int operator()(const sycl::device& device) const
            {
                return device.has(Wanted) ? 1 : -1;
            }
    };

    /// @brief Accepts the devices with every wanted aspect and no unwanted one.
    class AspectSelector
    {
        public:
            /// @brief Wants the aspects @p wanted and none of @p unwanted.
            AspectSelector(std::vector<sycl::aspect> wanted, std::vector<sycl::aspect> unwanted)
                : wanted_(static_cast<std::vector<sycl::aspect>&&>(wanted)),
                  unwanted_(static_cast<std::vector<sycl::aspect>&&>(unwanted))
            {
            }

            /// @brief Rates @p device.
            int operator()(const sycl::device& device) const
            {
                for (const sycl::aspect feature : wanted_)
                {
                    if (!device.has(feature))
                    {
                        return -1;
                    }
                }
                for (const sycl::aspect feature : unwanted_)
                {
                    if (device.has(feature))
                    {
                        return -1;
                    }
                }
                return 1;
            }

        private:
            std::vector<sycl::aspect> wanted_;
            std::vector<sycl::aspect> unwanted_;
    };
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Selects the default device, which `SY_DEVICE_FILTER` narrows.
        inline constexpr SushiSYCL::Api::DefaultSelector default_selector_v{};

        /// @brief Selects a CPU.
        inline constexpr SushiSYCL::Api::KindSelector<aspect::cpu> cpu_selector_v{};

        /// @brief Selects a GPU.
        inline constexpr SushiSYCL::Api::KindSelector<aspect::gpu> gpu_selector_v{};

        /// @brief Selects another processor.
        inline constexpr SushiSYCL::Api::KindSelector<aspect::accelerator> accelerator_selector_v{};

        /// @brief Returns a selector of devices with every aspect of @p wanted and none of
        /// @p unwanted.
        [[nodiscard]] inline auto aspect_selector(const std::vector<aspect>& wanted,
                                                  const std::vector<aspect>& unwanted = {})
        {
            return SushiSYCL::Api::AspectSelector(wanted, unwanted);
        }

        /// @brief Returns a selector of devices with every aspect of @p wanted.
        template <typename... Aspects,
                  std::enable_if_t<(std::is_same_v<Aspects, aspect> && ...), int> = 0>
        [[nodiscard]] auto aspect_selector(Aspects... wanted)
        {
            return SushiSYCL::Api::AspectSelector({wanted...}, {});
        }

        /// @brief Returns a selector of devices with every aspect of @p Wanted.
        template <aspect... Wanted>
        [[nodiscard]] auto aspect_selector()
        {
            return SushiSYCL::Api::AspectSelector({Wanted...}, {});
        }
    } // namespace sushisycl_v0
} // namespace sycl
