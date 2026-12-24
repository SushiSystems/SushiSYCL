/**************************************************************************/
/* cuda_streams.cpp                                                       */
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
 * @file cuda_streams.cpp
 * @brief Gives copies to the streams of an NVIDIA GPU.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include "cuda_streams.hpp"

#include <cstdint>
#include <utility>

#include <SushiSYCL/cuda_interface/device_traits.hpp>
#include <SushiSYCL/cuda_interface/driver_address.hpp>

#include "cuda_memory_type.hpp"

namespace SushiSYCL::CudaBackend
{
    using CudaInterface::address_of;

    namespace
    {
        /// @brief Returns how many groups per dimension @p device launches; the driver sets no
        /// limit to the work-items of all groups.
        Runtime::GridLimits limits_of(const CudaDevice& device)
        {
            const auto ask = [&](CudaAttribute attribute)
            {
                return CudaInterface::read_attribute<CudaVendor>(device.api(), attribute,
                                                                 device.number());
            };
            constexpr std::uint64_t K_NO_LIMIT = ~std::uint64_t{0};
            return {{ask(CudaAttribute::GroupCountZ), ask(CudaAttribute::GroupCountY),
                     ask(CudaAttribute::GroupCountX)},
                    {K_NO_LIMIT, K_NO_LIMIT, K_NO_LIMIT}};
        }
    } // namespace

    CudaStreams::CudaStreams(std::shared_ptr<const CudaDevice> device)
        : DriverStreams(device, limits_of(*device))
    {
    }

    Status CudaStreams::copy(GpuBackend::StreamHandle stream, void* destination, const void* source,
                             std::size_t size)
    {
        return device().call(device().api().memcpy_async, address_of<CudaAddress>(destination),
                             address_of<CudaAddress>(source), size, object_of(stream));
    }

    Status CudaStreams::copy_rows(GpuBackend::StreamHandle stream, const GpuBackend::RowCopy& rows)
    {
        const Status entered = device().enter();
        if (entered != Status::Ok)
        {
            return entered;
        }
        const CudaApi& api = device().api();
        CudaRowCopy copy;
        copy.source_type = memory_type_of(api, rows.source);
        copy.source_host = rows.source;
        copy.source_device = address_of<CudaAddress>(rows.source);
        copy.source_pitch = rows.source_stride;
        copy.destination_type = memory_type_of(api, rows.destination);
        copy.destination_host = rows.destination;
        copy.destination_device = address_of<CudaAddress>(rows.destination);
        copy.destination_pitch = rows.destination_stride;
        copy.width = rows.row_size;
        copy.height = rows.row_count;
        return device().call(api.memcpy_2d_async, &copy, object_of(stream));
    }
} // namespace SushiSYCL::CudaBackend
