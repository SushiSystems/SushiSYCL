# Extensions

**Status:** Open — phases 1-4 to be verified
**About:** The oneAPI extensions the consumers use besides graphs, memory and semaphores shared with Vulkan among them, each a module behind a runtime capability
**Modules:** `modules/extension/`, `modules/runtime/device_architecture/`, `modules/runtime/external_resources/`, `modules/runtime/group_progress/`, `modules/runtime/intel_device_info/`, `modules/runtime/matrix_products/`, `modules/runtime/peer_access/`

## Problem

The consumers reach past SYCL 2020 into the extensions Intel publishes with DPC++, and they detect
each one by its feature-test macro or by `__has_include`:

| Extension | Who uses it, and for what |
| --- | --- |
| `sycl_ext_oneapi_enqueue_functions` | sushiruntime: `ext::oneapi::experimental::submit` and the launch functions that return no event |
| `sycl_ext_oneapi_enqueue_barrier` | sushiruntime: `queue::ext_oneapi_submit_barrier` |
| `sycl_ext_oneapi_peer_access` | sushiruntime: `ext_oneapi_can_access_peer`, `ext_oneapi_enable_peer_access` |
| `sycl_ext_oneapi_bindless_images`, external memory part | sushiruntime: `import_external_memory`, `map_external_linear_memory`, `unmap_external_linear_memory`, `release_external_memory`, `supports_importing_handle_type`, the aspect `ext_oneapi_external_memory_import` |
| `sycl_ext_oneapi_bindless_images`, external semaphore part | sushiruntime's planned phase 2b: a Vulkan timeline semaphore waited on and signalled in a queue, in place of a host wait |
| `sycl_ext_intel_device_info` | sushiruntime: `uuid`, `pci_address`, `free_memory`, behind `SYCL_EXT_INTEL_DEVICE_INFO` at 2 and at 5; sushiblas: `memory_clock_rate`, `memory_bus_width` |
| `sycl_ext_oneapi_device_architecture` | sushiblas: the device's `architecture` |
| `sycl_ext_oneapi_forward_progress`, `sycl_ext_oneapi_root_group` | sushiblas: `work_group_progress_capabilities`, `use_root_sync`, `max_num_work_groups` (queried via `get_kernel_id` and `get_kernel_bundle<executable>` in `ticketed_launch.hpp`) |
| `sycl_ext_oneapi_kernel_properties` | sushiblas: `get(properties_tag)` on kernel objects |
| `sycl_ext_oneapi_group_local_memory` | sushiblas: `group_local_memory_for_overwrite` |
| `sycl_ext_oneapi_free_function_queries` | sushiblas: `this_work_item::get_sub_group` |
| `sycl_ext_oneapi_matrix` | sushiblas: `joint_matrix` half by half into float, K of 16, on NVIDIA and Intel GPUs, and `matrix_combinations` |
| `sycl_ext_oneapi_properties` | sushiblas: the lists the kernel properties and `joint_matrix_prefetch` take |

Each one needs the SYCL interface its specification gives, and most need something from a backend
that the core runtime interfaces do not carry: peer access, imported memory, a cooperative launch,
a fact about the device.

## Solution

Each extension is a module of the extension tier, holding the interface its specification defines,
under the namespace and header path the specification gives, so consumer code compiles unchanged.
An extension that needs a backend feature declares a capability interface in a runtime module of its
own; a backend implements the capabilities it can, and a device without one reports the extension's
aspect absent. An extension that needs a device fact declares its keys in its runtime module, with
the key type of `runtime/device_info`.

**Ruling: a member function belongs to the module of its class.** Several extensions add members to
`queue`, `handler` or `device`, and C++ lets nobody add one from outside. Those members, and the
enumerators of `aspect`, are declared in the API modules. A member that needs a type or a function
of the extension is defined in the extension's module, whose header the program includes to call it,
so the API module knows the name of the extension's type and nothing more. Everything else of an
extension, its types, free functions and device descriptors, is in its own module too, so an
extension without members edits no other module.

**Ruling: a feature-test macro promises the whole extension at its version, or it is not defined.**
SushiSYCL implements only the external memory and external semaphore parts of
`sycl_ext_oneapi_bindless_images`, so it does not define `SYCL_EXT_ONEAPI_BINDLESS_IMAGES`. Code
written for DPC++ would read the macro as a promise of images that SushiSYCL lacks. SushiSYCL
defines `SUSHISYCL_EXT_EXTERNAL_MEMORY` and `SUSHISYCL_EXT_EXTERNAL_SEMAPHORE` instead, and
sushiruntime tests either macro (FIRST_RELEASE). Where a version of an extension holds queries
a device cannot answer, as `sycl_ext_intel_device_info` holds Intel GPU counts, the specification
gates each query by an aspect, and SushiSYCL defines the macro and reports those aspects absent. The
macro is 5, the version the consumers test for. The names version 5 calls deprecated are left out.

**Ruling: `<sycl/sycl.hpp>` defines the macro of every extension.** A program asks the macro before it
includes the extension's header, which another implementation may not have. So a macro has a header of
its own in the extension's module where the rest is not in `<sycl/sycl.hpp>`, and the umbrella
includes that one alone.

**Ruling: Vulkan and SYCL share memory and order on the GPU.** SushiSYCL imports both the memory and
the semaphore a Vulkan program exports, so neither the data nor the wait passes through the host.
The owner named this as the interoperation the stack needs. Page
[EXTERNAL_RESOURCES](EXTERNAL_RESOURCES.md) holds the calls, the handle rules and what happens to a
signal after a failure.

**Ruling: the two kinds of shared objects are one module.** Memory and semaphores of Vulkan come by
the same handles, under the same rules about who owns them, from the same specification, and every
backend describes both to its driver with the same structures. They sit together in
`runtime/external_resources` and `extension/imported_resources`; a context still offers them as two
capabilities, because a device can have the first without the second.

**Ruling: a module name is used once.** The runtime module of an extension and its public module sit
in different tiers and still need different names, because a module's name is its build target and
its include folder. The runtime module is named for the capability, the public one for what it gives
the program.

**Ruling: a property states what it asks for.** Each kernel property has a function that adds its
part to the needs of the kernel, and the launch reads the sum. A new property is one more type, and
neither the queue nor the reading changes. The launch functions take no kernel property beside the
kernel, as the specification of the enqueue functions says, so the kernel's own `get` is the one
source.

**Ruling: a promise about progress is what every launch keeps.** The host and Level Zero keep a
started group running, so they promise `parallel` for work-groups. NVIDIA and AMD document no such
promise, so `cuda` and `hip` list `weakly_parallel` alone, though a cooperative launch gives more
there. A kernel whose groups wait for each other states `use_root_sync`, and sushiblas picks between
the two paths by the list. `root_group` and its barrier are left out, since no consumer calls them,
and the macro of that extension stays undefined.

**Ruling: an extension keeps its vendor's names.** The specification sets
`sycl::ext::<vendorstring>` aside so that extensions of different vendors do not collide, and
section 6.3.1 asks nothing else. SushiSYCL offers the same extension under the same name, which is
what lets consumer code compile unchanged, and publishes no second copy under a name of its own.

**Ruling: matrix support follows the combinations sushiblas uses.** On NVPTX `joint_matrix` covers
half by half into float with fragments of 16 by 16 by 16, through the target's matrix primitives
(DEVICE_LIBRARY). `matrix_combinations` lists exactly that on SM 7.0 and above, where clang has the
built-ins, and nothing on every other device. A matrix of another shape does not compile for NVIDIA.
For a target without matrix units every matrix compiles and its operations refuse: sushiblas keeps
the kernels of all vendors in one source and launches those the list allows.

Intel's matrix units are left out. SPIR-V reaches them through `OpTypeCooperativeMatrixKHR`, and
only Intel's fork of clang has a type for it; upstream clang 23 has none. An Intel GPU therefore
lists no product, and sushiblas takes its path without matrices there.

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
| `runtime/external_resources` | runtime | `ExternalMemoryCapability`, `ExternalSemaphoreCapability`, the kinds of handles, the keys of the kinds a device takes, and the two commands of a stream |
| `runtime/group_progress` | runtime | `CooperativeLaunchCapability`, which runs all groups of a launch at once and says how many that may be, and the keys of what a device promises about progress |
| `runtime/intel_device_info` | runtime | The keys and the aspects of the Intel device descriptors |
| `runtime/device_architecture` | runtime | The key of the device's architecture |
| `runtime/matrix_products` | runtime | The key of the fragments a device multiplies |
| `extension/property_lists` | extension | `properties`, `property_value`, and the sorting that makes two lists of the same properties one type |
| `extension/enqueue_functions` | extension | `submit`, `nd_launch`, `parallel_for`, `barrier` and the other functions without an event |
| `extension/peer_memory` | extension | The kinds of peer access and the members of `device` |
| `extension/imported_resources` | extension | The import, map, unmap and release calls, `supports_importing_handle_type`, the handle types, and the wait and signal members of `queue` and `handler` |
| `extension/intel_descriptors` | extension | The Intel device descriptors |
| `extension/architectures` | extension | The `architecture` enumeration, its descriptor and `if_architecture_is` |
| `extension/forward_progress` | extension | The progress capabilities and properties, `use_root_sync` |
| `extension/kernel_properties` | extension | `properties_tag`, `sub_group_size` and the other kernel properties, and what they ask of a launch |
| `extension/matrix` | extension | `joint_matrix` and its operations over the target's matrix primitives, `matrix_combinations`, the prefetch hint |

### How each maps

| Extension | Runtime path |
| --- | --- |
| Enqueue functions | The member functions of `queue` and `handler`, whose event is dropped. An in-order queue makes a marker when somebody asks for the end of a command, so a dropped event costs its share of the queue alone |
| Enqueue barrier | Members of `queue` and `handler`. On an in-order queue, a command without work behind the given events; on an out-of-order queue, the last barrier that every later command goes behind (API). A list that is given and empty holds nothing, as the specification says |
| Peer access | `PeerAccessCapability` on the context, for two devices of one backend. `cuda` calls `cuDeviceCanAccessPeer`, `cuDeviceGetP2PAttribute` and `cuCtxEnablePeerAccess`, and `hip` their twins. `level_zero` and `host` do not have it: Level Zero opens no device to another, it only answers whether two share memory. The development machine has one GPU of each vendor, so a real path between two GPUs stays unverified until it runs on a machine with two |
| External memory | `ExternalMemoryCapability` on all three GPU backends (page EXTERNAL_RESOURCES). Verification on Linux awaits a native Linux GPU or a confirmed WSL2 probe (BACKENDS, Open question 5) |
| External semaphores | `ExternalSemaphoreCapability`, a wait and a signal on the queue's stream (page EXTERNAL_RESOURCES) |
| Intel device info | Keys of `runtime/intel_device_info`, each beside an aspect. `cuda` and `hip` answer `uuid`, `pci_address` and `free_memory`; `level_zero` answers `uuid`, `pci_address`, `device_id` and the counts of an Intel GPU's units. The free memory is asked from the driver at every call, the rest once |
| Device architecture | The key of `runtime/device_architecture`, a number made of the vendor and the three parts of its version, so enumerators of a family compare as versions do and nobody keeps a table: `nvidia_gpu_sm_86` on the RTX 3080 Ti, `amd_gpu_gfx1036` on the integrated Radeon, `x86_64` on the host. A target states the same number at compile time, which `if_architecture_is` reads. SPIR-V states none, because the driver compiles it for the GPU it finds, so every condition is false there |
| Forward progress | The capabilities are keys of `runtime/group_progress`, one per scope relative to the scope around it, and the weakest on the way counts. A property that asks for more than the device promises throws `errc::feature_not_supported`. `use_root_sync` goes to `CooperativeLaunchCapability` instead of the plain launch: `cuLaunchCooperativeKernel` and its HIP twin, `zeCommandListAppendLaunchCooperativeKernel`, and one thread per group on `host`. The queue asks first how many groups run at once and refuses more with `errc::nd_range`; `kernel::ext_oneapi_get_info` answers `max_num_work_groups` with the same number |
| Kernel properties | Read at compile time from `get(properties_tag)` of the kernel's type, through `KernelNeeds` of the direct tier (API, page DIRECT), so the queue knows no extension. A size of a work-group is a constant in the kernel, `.reqntid` in the PTX and `LocalSize` in SPIR-V; `sub_group_size<N>` is `SubgroupSize` in SPIR-V (COMPILATION, page CODE_GENERATION). Groups the kernel does not take throw `errc::nd_range`, and a device without the size or an aspect throws `errc::kernel_not_supported` |
| Group local memory | `api/memory_spaces`, over the contract's `static_local<Size, Align>()` primitive (DEVICE_LIBRARY), which gives every call memory of its own, with leader placement construction and barrier for `group_local_memory` |
| Free function queries | `api/index_space`: a `sub_group` holds nothing and asks the target, so `this_work_item::get_sub_group` returns one without an item. `get_nd_item` and `get_work_group` are left out, since no consumer calls them, and the macro stays undefined |
| Matrix | The target's matrix primitives; `matrix_combinations` reads `K_HALF_PRODUCT_EDGE`, which `cuda` answers with 16 |

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | Enqueue functions, enqueue barrier, kernel properties and group local memory | built |
| 2 | Device architecture, Intel device information, forward progress and root groups | built |
| 3 | Peer access, and memory and semaphores shared with Vulkan, on the three GPU backends (page EXTERNAL_RESOURCES) | built |
| 4 | Property lists and joint_matrix on NVPTX | built |

## Open questions

1. Does a semaphore signal on Windows reach the GPU without a later call on the stream? NVIDIA's
   documentation does not say. Phase 3's large test signals once, makes no further CUDA call and
   lets Vulkan wait with a timeout; if the wait times out, the plugin follows each signal with a
   `cuStreamQuery` (BACKENDS, On Windows).
2. Does a Vulkan allocation made as a dedicated one need CUDA's dedicated flag at the import? The
   extension's descriptor has no field for it. The large test of phase 3 imports one allocation of
   each kind.
