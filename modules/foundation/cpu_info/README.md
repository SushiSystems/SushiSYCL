# cpu_info

An internal module: `read_cpu_info()` of `SushiSYCL/cpu_info/cpu_info.hpp` returns the name and maker
of the machine's CPU, its instruction set, its hardware threads, the size of the physical memory and
that of the largest cache a thread reaches, its highest frequency and the size of its vector registers.

| Fact | Windows | Linux |
| --- | --- | --- |
| Name, maker | The first processor's key in the registry | `model name` and `vendor_id` of `/proc/cpuinfo` |
| Memory | `GlobalMemoryStatusEx` | `sysconf` |
| Cache | `GetLogicalProcessorInformationEx` | `/sys/devices/system/cpu/cpu0/cache` |
| Frequency | `~MHz` of the first processor's key, which is the base frequency | `cpuinfo_max_freq` of `cpufreq`, else `cpu MHz` of `/proc/cpuinfo` |
| Vector registers | `IsProcessorFeaturePresent` | `flags` of `/proc/cpuinfo` |

An ARM Linux kernel gives neither a model name nor a vendor in `/proc/cpuinfo`. The name is then that
of the instruction set, `aarch64`, and the maker is `unknown`. A virtual machine may hide its caches;
their sizes are then 0. On ARM the size of a vector register is that of Advanced SIMD, 16 bytes, also
where the processor has the wider registers of SVE.

The module depends on the standard library and the operating system.

The tests are in `tests/foundation/cpu_info/`.
