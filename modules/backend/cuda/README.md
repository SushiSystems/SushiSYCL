# cuda

The backend that runs kernels on NVIDIA GPUs, built as the plugin `sushisycl_backend_cuda`. The code
is an internal module, so its tests reach it without the plugin; `source/plugin_entry.cpp` alone
belongs to the plugin.

| Header | Holds |
| --- | --- |
| `cuda_backend.hpp` | `CudaBackend`, which lists the GPUs of the machine as one platform |
| `cuda_driver.hpp` | `open_cuda_driver()`, which returns the `GpuDriver` of one GPU in its primary context |
| `usable_cuda_code.hpp` | The code of an image that fits a GPU, the best first |
| `cuda_library.hpp` | `load_cuda_api()`, which finds the driver's functions |
| `driver_api.hpp` | The types, numbers and functions of the driver that are called |

The plugin builds with no file from NVIDIA. It loads `nvcuda.dll` or `libcuda.so.1` at run time and
finds every function through `cuGetProcAddress_v2`, so it needs a driver of CUDA 12.0 or later. On a
machine without one it lists no device and writes one `INFO` line.

A GPU gets the newest cubin of its major version that is not newer than itself. Without one, the
driver compiles the PTX of the image, newest first. A target such as `nvidia_gpu_sm_75-generic` has PTX
alone.

A group may have all the local memory a device tells: the most CUDA gives a kernel that asks for
more than its default of 48 KB, less what the driver keeps. That is 101,376 bytes on an SM 8.6.
`CudaModules::find_function` asks for it with `cuFuncSetAttribute`, once for each kernel, and leaves
out the kernel's own local variables.

A device works in its primary context, which the CUDA runtime uses too, so raw CUDA code of the same
process can read this backend's memory. A call makes the context current only when another one is.

A device tells its architecture, such as SM 8.6, its UUID and its PCI address when it is listed. Its
free memory is asked from the driver at every question, in the primary context, and the thread gets
its own context back.

A graph becomes one graph of the driver, instantiated once, so a launch is one `cuGraphLaunch`
(`source/cuda_graphs.hpp`). An update sets kernels and fills in place, and a copy whose two sides
stay in the same kind of memory. Any other copy needs a new graph.

How streams, markers, memory, launches and graphs behave is in
`modules/backend/gpu_driver/README.md`. The calls HIP has too are in
`modules/backend/cuda_interface/`. `source/` holds the rest: the primary context, the load of a
module with its log, copies of rows, and the nodes of a graph for copies and sets.

The module depends on `backend_interface`, `cuda_interface`, `device_image`, `dynamic_library`,
`gpu_driver` and `status`, and its sources on `logging`, `target_contract`, `target_nvptx` and
`version`.

The tests are in `tests/backend/cuda/`.
