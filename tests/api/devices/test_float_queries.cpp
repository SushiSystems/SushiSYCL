/**************************************************************************/
/* test_float_queries.cpp                                                 */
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
 * @file test_float_queries.cpp
 * @brief Tests what the host device tells about its floating-point arithmetic.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/float_queries.hpp>

#include <gtest/gtest.h>

#include <vector>

#include <SushiSYCL/device_info/float_features.hpp>
#include <SushiSYCL/devices/device.hpp>

#include "host_device.hpp"

namespace question = sycl::info::device;
using sycl::info::fp_config;
using SushiSYCL::Runtime::FloatFeature;

// The number a backend answers with is the enumerator a program reads.
static_assert(static_cast<int>(fp_config::denorm) == static_cast<int>(FloatFeature::Denormals) &&
              static_cast<int>(fp_config::inf_nan) ==
                  static_cast<int>(FloatFeature::InfinityAndNaN) &&
              static_cast<int>(fp_config::round_to_nearest) ==
                  static_cast<int>(FloatFeature::RoundToNearest) &&
              static_cast<int>(fp_config::round_to_zero) ==
                  static_cast<int>(FloatFeature::RoundToZero) &&
              static_cast<int>(fp_config::round_to_inf) ==
                  static_cast<int>(FloatFeature::RoundToInfinity) &&
              static_cast<int>(fp_config::fma) ==
                  static_cast<int>(FloatFeature::FusedMultiplyAdd) &&
              static_cast<int>(fp_config::correctly_rounded_divide_sqrt) ==
                  static_cast<int>(FloatFeature::RoundedDivideAndRoot) &&
              static_cast<int>(fp_config::soft_float) ==
                  static_cast<int>(FloatFeature::InSoftware));

TEST(Medium_FloatQueries, TellThatDoubleKeepsWhatSyclAsksFor)
{
    EXPECT_EQ(host_device().get_info<question::double_fp_config>(),
              (std::vector<fp_config>{fp_config::denorm, fp_config::inf_nan,
                                      fp_config::round_to_nearest, fp_config::round_to_zero,
                                      fp_config::round_to_inf, fp_config::fma}));
}

TEST(Medium_FloatQueries, TellThatFloatRoundsQuotientsToo)
{
    const std::vector<fp_config> features = host_device().get_info<question::single_fp_config>();
    ASSERT_EQ(features.size(), 7U);
    EXPECT_EQ(features.back(), fp_config::correctly_rounded_divide_sqrt);
}

TEST(Medium_FloatQueries, TellThatHalfIsNotFusedOnTheHost)
{
    EXPECT_EQ(host_device().get_info<question::half_fp_config>(),
              (std::vector<fp_config>{fp_config::denorm, fp_config::inf_nan,
                                      fp_config::round_to_nearest}));
}
