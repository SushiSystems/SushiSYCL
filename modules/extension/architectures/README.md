# architectures

The oneAPI extension `sycl_ext_oneapi_device_architecture`, whose macro
`SYCL_EXT_ONEAPI_DEVICE_ARCHITECTURE` is 1.

| Header | Holds |
| --- | --- |
| `architecture.hpp` | `architecture`, the list of the specification |
| `vendor_versions.hpp` | The number of an enumerator from the version its vendor gives it |
| `listed_architecture.hpp` | `listed_architecture`, which turns a device's number into an enumerator |
| `arch_category.hpp` | `arch_category` and which architecture belongs to it |
| `architecture_descriptor.hpp` | `info::device::architecture`, and `device::ext_oneapi_architecture_is` |
| `architecture_conditions.hpp` | What the functions below ask of the pass that compiles a kernel |
| `if_architecture.hpp` | `if_architecture_is` and its relatives, for kernels |

An enumerator is the number `architecture_number` of `target_contract` gives a version, so
enumerators of one family compare as versions do, and a backend and a target name an architecture
without a table. An architecture the list lacks, such as an NVIDIA GPU of compute capability 12.0,
is `unknown` to the descriptor and to a kernel.

Kernels for Intel are SPIR-V, which the driver compiles for the GPU it finds. Such a pass knows no
architecture, so every condition is false there and `otherwise` runs.

The declarations of `ext_oneapi_architecture_is` are in `api/devices`, beside the class, and their
definitions here.

The tests are in `tests/extension/architectures/`.
