# cpu_info

An internal module: `read_cpu_info()` of `SushiSYCL/cpu_info/cpu_info.hpp` returns the name and maker
of the machine's CPU, its hardware threads and the size of the physical memory.

| Fact | Windows | Linux |
| --- | --- | --- |
| Name, maker | The first processor's key in the registry | `model name` and `vendor_id` of `/proc/cpuinfo` |
| Memory | `GlobalMemoryStatusEx` | `sysconf` |

An ARM Linux kernel gives neither a model name nor a vendor in `/proc/cpuinfo`. The name is then that
of the instruction set, `aarch64`, and the maker is `unknown`.

The module depends on the standard library and the operating system.

The tests are in `tests/foundation/cpu_info/`.
