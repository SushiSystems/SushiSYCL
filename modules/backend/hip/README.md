# hip

The backend that runs kernels on AMD GPUs, built as the plugin `sushisycl_backend_hip`. The code is
an internal module, so its tests reach it without the plugin; `source/plugin_entry.cpp` alone
belongs to the plugin.

| Header | Holds |
| --- | --- |
| `hip_backend.hpp` | `HipBackend`, which lists the GPUs of the machine as one platform |
| `hip_driver.hpp` | `open_hip_driver()`, which returns the `GpuDriver` of one GPU |
| `usable_hip_code.hpp` | The code object of an image that fits a GPU |
| `hip_library.hpp` | `load_hip_api()`, which finds HIP's functions |
| `driver_api.hpp` | The types, numbers and functions of HIP that are called |

The plugin builds with no file from AMD. It loads HIP 7 or HIP 6 at run time: `amdhip64_7.dll` or
`amdhip64_6.dll` on Windows, `libamdhip64.so.7` or `libamdhip64.so.6` on Linux. On a machine without
either it lists no device and writes one `INFO` line. HIP 5, whose library is `amdhip64.dll`, is not
loaded, since its device properties are laid out differently; a newer AMD driver replaces it.

A code object runs on the architecture it was compiled for, or on every GPU of a generic one. So a
program is compiled with `amd_gpu_gfx<NNNN>` for the GPUs it is tuned for and with names such as
`amd_gpu_gfx10-3-generic` for the rest of their families. A GPU gets the code of its own architecture
first. The kernels need sub-groups of 32 work-items, as RDNA GPUs have; a GPU with waves of 64 is not
listed.

A device tells its architecture, its UUID and its PCI address when it is listed. Its free memory is
asked from HIP at every question, and the thread's current device stays what it was.

A graph becomes one graph of HIP, instantiated once, so a launch is one `hipGraphLaunch`
(`source/hip_graphs.hpp`). An update sets nodes in place under the same conditions as in `cuda`.

## Shared memory

A device offers shared USM whether or not it moves managed pages. Without them HIP gives memory of the
host in `hipMallocManaged`, which the GPU reads over the bus on a card and in place on an integrated
GPU. The aspect for atomics in shared memory follows the driver's attributes.

## The rest

How streams, markers, memory, launches and graphs behave is in
`modules/backend/gpu_driver/README.md`. HIP does not tell the size of a kernel's object, so a launch
is not checked against it. The calls CUDA has too are in `modules/backend/cuda_interface/`.
`source/` holds the rest: the current device, the load of a code object, copies of rows, the kinds
of semaphore AMD's driver can import, and the nodes of a graph for copies and sets.

The module depends on `backend_interface`, `cuda_interface`, `device_image`, `dynamic_library`,
`gpu_driver` and `status`, and its sources on `external_resources`, `logging`, `target_amdgcn` and
`version`.

The tests are in `tests/backend/hip/`.
