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

#include <charconv>
#include <cstddef>
#include <fstream>
#include <locale>
#include <sstream>
#include <string_view>
#include <system_error>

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

        /// @brief Returns the first word of the file @p path, or nothing.
        std::string read_word(const std::string& path)
        {
            std::ifstream file(path);
            std::string word;
            file >> word;
            return word;
        }

        /// @brief Returns the number @p text begins with, times 1,024 for each step of its unit `K`,
        /// `M` or `G`, or 0.
        std::uint64_t parse_size(std::string_view text)
        {
            std::uint64_t size = 0;
            const char* const end = text.data() + text.size();
            const auto [rest, error] = std::from_chars(text.data(), end, size);
            if (error != std::errc{})
            {
                return 0;
            }
            constexpr std::string_view K_UNITS = "KMG";
            const std::size_t unit = rest == end ? std::string_view::npos : K_UNITS.find(*rest);
            return unit == std::string_view::npos ? size : size << (10 * (unit + 1));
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

    CacheSize read_last_cache()
    {
        CacheSize last;
        for (std::uint32_t index = 0;; ++index)
        {
            const std::string folder =
                "/sys/devices/system/cpu/cpu0/cache/index" + std::to_string(index) + "/";
            const auto level = static_cast<std::uint32_t>(parse_size(read_word(folder + "level")));
            if (level == 0)
            {
                return last;
            }
            if (level > last.level && read_word(folder + "type") != "Instruction")
            {
                last = {level, parse_size(read_word(folder + "size")),
                        parse_size(read_word(folder + "coherency_line_size"))};
            }
        }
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

    std::uint32_t read_clock_mhz()
    {
        constexpr std::uint64_t K_KILOHERTZ_PER_MEGAHERTZ = 1000;
        const std::uint64_t kilohertz =
            parse_size(read_word("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq"));
        if (kilohertz != 0)
        {
            return static_cast<std::uint32_t>(kilohertz / K_KILOHERTZ_PER_MEGAHERTZ);
        }
        // A virtual machine often has no cpufreq; the kernel then tells the present frequency alone.
        std::istringstream present(read_cpuinfo_field("cpu MHz"));
        double megahertz = 0;
        present.imbue(std::locale::classic());
        return present >> megahertz ? static_cast<std::uint32_t>(megahertz) : 0;
    }

    std::uint32_t read_vector_bytes()
    {
        // The kernel lists the instructions a program may use, so a set it turned off is not there.
        const std::string features = read_cpuinfo_field("flags") + " ";
        if (features.contains(" avx512f "))
        {
            return K_AVX512_VECTOR_BYTES;
        }
        return features.contains(" avx2 ") ? K_AVX2_VECTOR_BYTES : K_LEAST_VECTOR_BYTES;
    }
} // namespace SushiSYCL::Detail

#endif
