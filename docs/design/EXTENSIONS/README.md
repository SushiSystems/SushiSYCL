# Extensions

**Status:** Open — phases 1-4 to be verified
**About:** The oneAPI extensions the consumers use besides graphs, each a module behind a runtime capability
**Modules:** none

## Problem

The consumers reach past SYCL 2020 into the extensions Intel publishes with DPC++, and they detect
each one by its feature-test macro or by `__has_include`:

| Extension | Who uses it, and for what |
| --- | --- |
| `sycl_ext_oneapi_enqueue_functions` | sushiruntime: `ext::oneapi::experimental::submit` and the launch functions that return no event |
| `sycl_ext_oneapi_enqueue_barrier` | sushiruntime: `queue::ext_oneapi_submit_barrier` |
| `sycl_ext_oneapi_peer_access` | sushiruntime: `ext_oneapi_can_access_peer`, `ext_oneapi_enable_peer_access` |
| `sycl_ext_oneapi_bindless_images`, external memory part | sushiruntime: `import_external_memory`, `release_external_memory`, the aspect `ext_oneapi_external_memory_import` |
| `sycl_ext_intel_device_info` | sushiruntime: `uuid`, `pci_address`, `free_memory`, behind `SYCL_EXT_INTEL_DEVICE_INFO` at 2 and at 5 |
| `sycl_ext_oneapi_device_architecture` | sushiblas: the device's `architecture` |
| `sycl_ext_oneapi_forward_progress`, `sycl_ext_oneapi_root_group` | sushiblas: `work_group_progress_capabilities`, `use_root_sync` |
| `sycl_ext_oneapi_kernel_properties` | sushiblas: `get(properties_tag)` on kernel objects |
| `sycl_ext_oneapi_group_local_memory` | sushiblas: `group_local_memory_for_overwrite` |
| `sycl_ext_oneapi_matrix` | sushiblas: `joint_matrix` half by half into float, K of 16, on NVIDIA GPUs |

Each one needs the SYCL interface its specification gives, and most need something from a backend
that the core runtime interfaces do not carry: peer access, imported memory, a cooperative launch,
a fact about the device.

## Solution

Each extension is a module of the extension tier, holding the interface its specification defines,
under the namespace and header path the specification gives, so consumer code compiles unchanged.
An extension that needs a backend feature declares a capability interface in a runtime module of its
own; a backend implements the capabilities it can, and a device without one reports the extension's
aspect absent. An extension that needs a device fact declares its keys in its runtime module, with
the key type of `runtime/device_info`. Adding an extension therefore adds modules and edits none.

**Ruling: a feature-test macro promises the whole extension at its version, or it is not defined.**
SushiSYCL implements only the external memory part of `sycl_ext_oneapi_bindless_images`, so it does
not define `SYCL_EXT_ONEAPI_BINDLESS_IMAGES`. Code written for DPC++ would read the macro as a
promise of images that SushiSYCL lacks. SushiSYCL defines `SUSHISYCL_EXT_EXTERNAL_MEMORY` instead,
and sushiruntime tests either macro (FIRST_RELEASE). Where a version of an extension holds queries
a device cannot answer, as `sycl_ext_intel_device_info` holds Intel GPU counts, the specification
gates each query by an aspect, and SushiSYCL defines the macro and reports those aspects absent.

**Ruling: matrix support follows the combinations sushiblas uses.** On NVPTX `joint_matrix` covers
half by half into float with fragments of 16 by 16 by 16, through the target's matrix primitives
(DEVICE_LIBRARY). `matrix_combinations` lists exactly that on SM 8.0 and above and nothing on the
host device.

## Literature review

- **The extension specifications** in intel/llvm
  ([sycl/doc/extensions](https://github.com/intel/llvm/tree/sycl/sycl/doc/extensions)) define each
  interface, its feature-test macro and its versions. SushiSYCL takes each interface's names,
  header paths and macros from them.
- **CUDA Driver API** ([NVIDIA](https://docs.nvidia.com/cuda/cuda-driver-api/)) supplies each
  backend half: `cuDeviceCanAccessPeer` and `cuCtxEnablePeerAccess` for peer access,
  `cuImportExternalMemory` and `cuExternalMemoryGetMappedBuffer` for external memory,
  `cuLaunchCooperativeKernel` for a launch whose work-groups may wait on each other.
- **DPC++'s CUDA adapter** implements the same extensions over the same calls; SushiSYCL reads its
  behaviour as the reference for edge cases the specifications leave open, such as which aspect a
  CUDA device reports for a query only Intel hardware answers.

## Design

### Modules

| Module | Tier | Owns |
| --- | --- | --- |
| `runtime/peer_access` | runtime | The `PeerAccessCapability` interface |
| `runtime/external_memory` | runtime | The `ExternalMemoryCapability` interface: import a handle, map it, release it |
| `runtime/forward_progress` | runtime | The `CooperativeLaunchCapability` interface and the keys of the progress capabilities |
| `runtime/intel_device_info` | runtime | The keys of the Intel device descriptors |
| `runtime/device_architecture` | runtime | The key of the device's architecture |
| `extension/enqueue_functions` | extension | `submit`, `nd_launch`, `parallel_for` and the other launch functions without an event |
| `extension/enqueue_barrier` | extension | `ext_oneapi_submit_barrier`, with and without a list of events |
| `extension/peer_access` | extension | The peer access queries and calls on `device` |
| `extension/external_memory` | extension | `import_external_memory`, `release_external_memory`, the handle types, the aspect |
| `extension/intel_device_info` | extension | The Intel device descriptors and their aspects |
| `extension/device_architecture` | extension | The `architecture` enumeration and `ext_oneapi_architecture_is` |
| `extension/forward_progress` | extension | The progress capabilities, root groups, `use_root_sync` |
| `extension/kernel_properties` | extension | `properties`, `properties_tag`, `sub_group_size` and the other kernel properties |
| `extension/group_local_memory` | extension | `group_local_memory_for_overwrite` and `group_local_memory` |
| `extension/matrix` | extension | `joint_matrix` and its operations over the target's matrix primitives |

### How each maps

| Extension | Runtime path |
| --- | --- |
| Enqueue functions | The in-order queue's launch path with no event object made |
| Enqueue barrier | An empty command whose dependencies are the given events, or every command before it |
| Peer access | `PeerAccessCapability` on the context; `cuda` answers it, `host` does not have it |
| External memory | `ExternalMemoryCapability`; `cuda` imports Win32 NT handles and file descriptors |
| Intel device info | Keys of `runtime/intel_device_info`; `cuda` answers `uuid`, `pci_address` and `free_memory` |
| Device architecture | The key of `runtime/device_architecture`: `nvidia_gpu_sm_86` on the RTX 3080 Ti, `x86_64` on the host |
| Forward progress | `use_root_sync` launches through `CooperativeLaunchCapability`; the progress capabilities are keys of `runtime/forward_progress` |
| Kernel properties | Read from the kernel object at compile time in the launch template; a sub-group size the device lacks throws `errc::kernel_not_supported` |
| Group local memory | The contract's `static_local` primitive (DEVICE_LIBRARY), with a tag per call site |
| Matrix | The target's matrix primitives |

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | Enqueue functions, enqueue barrier, kernel properties and group local memory | planned |
| 2 | Device architecture, Intel device information, forward progress and root groups | planned |
| 3 | Peer access and external memory import on cuda | planned |
| 4 | joint_matrix on NVPTX | planned |

## Open questions

1. Does the SYCL specification let one implementation define names in another vendor's
   `sycl::ext::<vendor>` namespace? The consumers need the oneAPI names; the specification's text on
   vendor extensions settles whether SushiSYCL should also publish them under `sycl::ext::sushisycl`.
2. Which version of `sycl_ext_intel_device_info` should SushiSYCL define? The consumers test for
   versions 2 and 5, and every query a version adds either has an answer or an aspect that says it
   has none.
