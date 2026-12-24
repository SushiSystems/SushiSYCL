/**************************************************************************/
/* spirv_math.hpp                                                         */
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
 * @file spirv_math.hpp
 * @brief Declares the math functions of kernels in SPIR-V.
 * @author Mustafa Garip
 * @see modules/device/target_spirv/README.md
 */

#pragma once

namespace SushiSYCL::TargetSpirv
{
/// @brief Declares @p name for `float` and `double` as an instruction of OpenCL.std.
#define SUSHISYCL_OPENCL_FUNCTION(name)                                                            \
    template <typename Number, typename... Others>                                                 \
    [[nodiscard]] static Number name(Number first, Others... others) noexcept                      \
    {                                                                                              \
        return __spirv_ocl_##name(first, others...);                                               \
    }

    /// @brief Computes with the instructions of OpenCL.std, whose code the driver supplies.
    struct SpirvMath
    {
            SUSHISYCL_OPENCL_FUNCTION(acos)
            SUSHISYCL_OPENCL_FUNCTION(acosh)
            SUSHISYCL_OPENCL_FUNCTION(asin)
            SUSHISYCL_OPENCL_FUNCTION(asinh)
            SUSHISYCL_OPENCL_FUNCTION(atan)
            SUSHISYCL_OPENCL_FUNCTION(atan2)
            SUSHISYCL_OPENCL_FUNCTION(atanh)
            SUSHISYCL_OPENCL_FUNCTION(cbrt)
            SUSHISYCL_OPENCL_FUNCTION(ceil)
            SUSHISYCL_OPENCL_FUNCTION(copysign)
            SUSHISYCL_OPENCL_FUNCTION(cos)
            SUSHISYCL_OPENCL_FUNCTION(cosh)
            SUSHISYCL_OPENCL_FUNCTION(cospi)
            SUSHISYCL_OPENCL_FUNCTION(erf)
            SUSHISYCL_OPENCL_FUNCTION(erfc)
            SUSHISYCL_OPENCL_FUNCTION(exp)
            SUSHISYCL_OPENCL_FUNCTION(exp10)
            SUSHISYCL_OPENCL_FUNCTION(exp2)
            SUSHISYCL_OPENCL_FUNCTION(expm1)
            SUSHISYCL_OPENCL_FUNCTION(fabs)
            SUSHISYCL_OPENCL_FUNCTION(floor)
            SUSHISYCL_OPENCL_FUNCTION(fma)
            SUSHISYCL_OPENCL_FUNCTION(fmax)
            SUSHISYCL_OPENCL_FUNCTION(fmin)
            SUSHISYCL_OPENCL_FUNCTION(fmod)
            SUSHISYCL_OPENCL_FUNCTION(hypot)
            SUSHISYCL_OPENCL_FUNCTION(ldexp)
            SUSHISYCL_OPENCL_FUNCTION(lgamma)
            SUSHISYCL_OPENCL_FUNCTION(log)
            SUSHISYCL_OPENCL_FUNCTION(log10)
            SUSHISYCL_OPENCL_FUNCTION(log1p)
            SUSHISYCL_OPENCL_FUNCTION(log2)
            SUSHISYCL_OPENCL_FUNCTION(pow)
            SUSHISYCL_OPENCL_FUNCTION(pown)
            SUSHISYCL_OPENCL_FUNCTION(remainder)
            SUSHISYCL_OPENCL_FUNCTION(rint)
            SUSHISYCL_OPENCL_FUNCTION(round)
            SUSHISYCL_OPENCL_FUNCTION(rsqrt)
            SUSHISYCL_OPENCL_FUNCTION(sin)
            SUSHISYCL_OPENCL_FUNCTION(sinh)
            SUSHISYCL_OPENCL_FUNCTION(sinpi)
            SUSHISYCL_OPENCL_FUNCTION(sqrt)
            SUSHISYCL_OPENCL_FUNCTION(tan)
            SUSHISYCL_OPENCL_FUNCTION(tanh)
            SUSHISYCL_OPENCL_FUNCTION(tgamma)
            SUSHISYCL_OPENCL_FUNCTION(trunc)

            /// @brief Returns the sine of @p x and writes its cosine to @p cosine.
            template <typename Number>
            [[nodiscard]] static Number sincos(Number x, Number& cosine) noexcept
            {
                Number written;
                const Number sine = __spirv_ocl_sincos(x, &written);
                cosine = written;
                return sine;
            }
    };

#undef SUSHISYCL_OPENCL_FUNCTION
} // namespace SushiSYCL::TargetSpirv
