/**************************************************************************/
/* system_cpu_windows.cpp                                                 */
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
 * @file system_cpu_windows.cpp
 * @brief Defines the CPU's facts over the registry and GlobalMemoryStatusEx.
 * @author Mustafa Garip
 * @see modules/foundation/cpu_info/README.md
 */

#include "system_cpu.hpp"

#if defined(_WIN32)

#include <cstddef>
#include <vector>

#if !defined(NOMINMAX)
#define NOMINMAX
#endif
#if !defined(WIN32_LEAN_AND_MEAN)
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace SushiSYCL::Detail
{
    namespace
    {
        /// @brief Names the registry key of the first processor.
        constexpr const char* K_KEY = "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0";

        /// @brief Returns the text @p value of the first processor's registry key, or nothing.
        std::string read_processor_value(const char* value)
        {
            DWORD size = 0;
            if (RegGetValueA(HKEY_LOCAL_MACHINE, K_KEY, value, RRF_RT_REG_SZ, nullptr, nullptr,
                             &size) != ERROR_SUCCESS)
            {
                return {};
            }
            std::string text(size, '\0');
            if (RegGetValueA(HKEY_LOCAL_MACHINE, K_KEY, value, RRF_RT_REG_SZ, nullptr, text.data(),
                             &size) != ERROR_SUCCESS)
            {
                return {};
            }
            text.resize(size);
            return text;
        }
    } // namespace

    std::string read_cpu_name()
    {
        return read_processor_value("ProcessorNameString");
    }

    std::string read_cpu_vendor()
    {
        return read_processor_value("VendorIdentifier");
    }

    std::string read_architecture()
    {
        SYSTEM_INFO info{};
        GetNativeSystemInfo(&info);
        switch (info.wProcessorArchitecture)
        {
            case PROCESSOR_ARCHITECTURE_AMD64: return "x86_64";
            case PROCESSOR_ARCHITECTURE_ARM64: return "aarch64";
            default: return "unknown";
        }
    }

    CacheSize read_last_cache()
    {
        DWORD size = 0;
        static_cast<void>(GetLogicalProcessorInformationEx(RelationCache, nullptr, &size));
        std::vector<std::byte> records(size);
        auto* const first =
            reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(records.data());
        if (size == 0 || GetLogicalProcessorInformationEx(RelationCache, first, &size) == FALSE)
        {
            return {};
        }
        CacheSize last;
        for (DWORD offset = 0; offset < size;)
        {
            const auto& record = *reinterpret_cast<const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(
                records.data() + offset);
            const CACHE_RELATIONSHIP& cache = record.Cache;
            if (cache.Type != CacheInstruction && cache.Level > last.level)
            {
                last = {cache.Level, cache.CacheSize, cache.LineSize};
            }
            offset += record.Size;
        }
        return last;
    }

    std::uint64_t read_memory_bytes()
    {
        MEMORYSTATUSEX status{};
        status.dwLength = sizeof(status);
        return GlobalMemoryStatusEx(&status) != FALSE ? status.ullTotalPhys : 0;
    }

    std::uint32_t read_clock_mhz()
    {
        DWORD frequency = 0;
        DWORD size = sizeof(frequency);
        return RegGetValueA(HKEY_LOCAL_MACHINE, K_KEY, "~MHz", RRF_RT_REG_DWORD, nullptr,
                            &frequency, &size) == ERROR_SUCCESS
                   ? frequency
                   : 0;
    }

    std::uint32_t read_vector_bytes()
    {
        if (IsProcessorFeaturePresent(PF_AVX512F_INSTRUCTIONS_AVAILABLE) != FALSE)
        {
            return K_AVX512_VECTOR_BYTES;
        }
        return IsProcessorFeaturePresent(PF_AVX2_INSTRUCTIONS_AVAILABLE) != FALSE
                   ? K_AVX2_VECTOR_BYTES
                   : K_LEAST_VECTOR_BYTES;
    }
} // namespace SushiSYCL::Detail

#endif
