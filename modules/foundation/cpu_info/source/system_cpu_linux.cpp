/**************************************************************************/
/* system_cpu_linux.cpp                                                   */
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
 * @file system_cpu_linux.cpp
 * @brief Defines the CPU's facts over /proc/cpuinfo, uname and sysconf.
 * @author Mustafa Garip
 * @see modules/foundation/cpu_info/README.md
 */

#include "system_cpu.hpp"

#if defined(__linux__)

#include <cstddef>
#include <fstream>
#include <string_view>

#include <sys/utsname.h>
#include <unistd.h>

namespace SushiSYCL::Detail
{
    namespace
    {
        /// @brief Returns the value of the first line of /proc/cpuinfo named @p field, or nothing.
        std::string read_cpuinfo_field(std::string_view field)
        {
            std::ifstream file("/proc/cpuinfo");
            std::string line;
            while (std::getline(file, line))
            {
                const std::size_t colon = line.find(':');
                if (colon != std::string::npos && line.starts_with(field) &&
                    line.find_first_not_of(" \t", field.size()) == colon)
                {
                    return line.substr(colon + 1);
                }
            }
            return {};
        }
    } // namespace

    std::string read_cpu_name()
    {
        return read_cpuinfo_field("model name");
    }

    std::string read_cpu_vendor()
    {
        return read_cpuinfo_field("vendor_id");
    }

    std::string read_architecture()
    {
        utsname system{};
        return uname(&system) == 0 ? system.machine : "unknown";
    }

    std::uint64_t read_memory_bytes()
    {
        const long pages = sysconf(_SC_PHYS_PAGES);
        const long page_size = sysconf(_SC_PAGE_SIZE);
        if (pages < 0 || page_size < 0)
        {
            return 0;
        }
        return static_cast<std::uint64_t>(pages) * static_cast<std::uint64_t>(page_size);
    }
} // namespace SushiSYCL::Detail

#endif
