/**************************************************************************/
/* fake_cuda.hpp                                                          */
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
 * @file fake_cuda.hpp
 * @brief Declares a CUDA driver that records its calls.
 * @author Mustafa Garip
 * @see tests/backend/cuda/README.md
 */

#pragma once

#include <cstddef>
#include <cstring>
#include <map>
#include <memory>
#include <string_view>

#include <SushiSYCL/cuda/driver_api.hpp>

#include "backend/fake_driver.hpp"

/// @brief Holds what the fake driver was asked and what it answers.
struct CudaRecord : FakeDriverRecord<SushiSYCL::CudaBackend::CudaTypes>
{
        std::map<SushiSYCL::CudaBackend::CudaAddress, unsigned>
            memory_types;                         /**< Knows the memory of the driver. */
        std::map<int, int> kernel_limits;         /**< Knows what kernels were allowed. */
        void* current = nullptr;                  /**< Is the thread's current context. */
        SushiSYCL::CudaBackend::CudaRowCopy rows; /**< Is the last copy of rows. */
        SushiSYCL::CudaBackend::CudaCopyNode copy; /**< Is the last copy of a graph. */
        SushiSYCL::CudaBackend::CudaSetNode set;   /**< Is the last set of a graph. */
};

/// @brief Returns the record of the running test.
inline CudaRecord& cuda_record()
{
    static CudaRecord record;
    return record;
}

/// @brief Fills in the functions of contexts.
inline void add_fake_contexts(SushiSYCL::CudaBackend::CudaApi& api)
{
    api.device_get = [](int* device, int ordinal)
    {
        *device = ordinal;
        return 0;
    };
    api.primary_context_retain = [](void** context, int)
    {
        *context = &fake_handle;
        return cuda_record().answer("primary_context_retain");
    };
    api.primary_context_release = [](int)
    {
        return cuda_record().answer("primary_context_release");
    };
    api.context_get_current = [](void** context)
    {
        *context = cuda_record().current;
        return 0;
    };
    api.context_set_current = [](void* context)
    {
        cuda_record().current = context;
        return cuda_record().answer("context_set_current");
    };
}

/// @brief Fills in the nodes that copy and set memory.
inline void add_fake_nodes(SushiSYCL::CudaBackend::CudaApi& api)
{
    using namespace SushiSYCL::CudaBackend;
    api.graph_add_memcpy_node =
        [](void** node, void*, void* const*, std::size_t count, const CudaCopyNode* copy, void*)
    {
        *node = &fake_handle;
        cuda_record().earlier.push_back(count);
        cuda_record().copy = *copy;
        return cuda_record().answer("graph_add_memcpy_node");
    };
    api.graph_add_memset_node =
        [](void** node, void*, void* const*, std::size_t count, const CudaSetNode* set, void*)
    {
        *node = &fake_handle;
        cuda_record().earlier.push_back(count);
        cuda_record().set = *set;
        return cuda_record().answer("graph_add_memset_node");
    };
    api.graph_exec_memcpy_node_set_params = [](void*, void*, const CudaCopyNode* copy, void*)
    {
        cuda_record().copy = *copy;
        return cuda_record().answer("graph_exec_memcpy_node_set_params");
    };
    api.graph_exec_memset_node_set_params = [](void*, void*, const CudaSetNode* set, void*)
    {
        cuda_record().set = *set;
        return cuda_record().answer("graph_exec_memset_node_set_params");
    };
}

/// @brief Clears the record and returns the functions that write to it.
inline std::shared_ptr<const SushiSYCL::CudaBackend::CudaApi> fake_cuda()
{
    using namespace SushiSYCL::CudaBackend;
    cuda_record() = {};
    cuda_record().peer_atomics = K_PEER_ATOMICS;
    auto api = std::make_shared<CudaApi>();
    add_fake_functions<cuda_record>(*api);
    add_fake_contexts(*api);
    add_fake_nodes(*api);
    api->get_version = [](int* version)
    {
        *version = 12060;
        return 0;
    };
    api->pointer_get_attribute = [](void* value, int, CudaAddress address)
    {
        const auto found = cuda_record().memory_types.find(address);
        if (found == cuda_record().memory_types.end())
        {
            return K_ERROR_INVALID_VALUE;
        }
        *static_cast<unsigned*>(value) = found->second;
        return 0;
    };
    api->memcpy_2d_async = [](const CudaRowCopy* copy, void*)
    {
        cuda_record().rows = *copy;
        return cuda_record().answer("memcpy_2d_async");
    };
    api->module_load_data_ex = [](void** module, const void*, unsigned, int*, void** values)
    {
        *module = &fake_handle;
        constexpr std::string_view K_LOG = "line 1: a word ptxas does not know";
        std::memcpy(values[0], K_LOG.data(), K_LOG.size());
        return cuda_record().answer("module_load_data_ex");
    };
    api->func_set_attribute = [](void*, int attribute, int value)
    {
        cuda_record().kernel_limits[attribute] = value;
        return cuda_record().answer("func_set_attribute");
    };
    api->func_get_param_info = [](void*, std::size_t, std::size_t* offset, std::size_t* size)
    {
        *offset = 0;
        *size = 24;
        return cuda_record().answer("func_get_param_info");
    };
    return api;
}
