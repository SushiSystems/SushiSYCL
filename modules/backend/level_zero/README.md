# level_zero

The backend that runs kernels on Intel GPUs, built as the plugin `sushisycl_backend_level_zero`. The
code is an internal module, so its tests reach it without the plugin; `source/plugin_entry.cpp`
alone belongs to the plugin.

| Header | Holds |
| --- | --- |
| `level_zero_backend.hpp` | `LevelZeroBackend`, which lists the GPUs of each driver as one platform |
| `usable_spirv.hpp` | The SPIR-V modules of an image |
| `level_zero_library.hpp` | `load_level_zero_api()`, which finds the loader's functions |
| `level_zero_status.hpp` | What a result of Level Zero means |
| `driver_api.hpp` | The types, numbers and functions of Level Zero that are called |

The plugin builds with no file from Intel. It loads `ze_loader.dll` or `libze_loader.so.1` at run
time and needs a driver of Level Zero 1.7 or later, the first with in-order command lists. On a
machine without the loader it lists no device and writes one `INFO` line; an older driver gets one
`WARN` line with its version.

A program compiled with `spir64` runs on every Intel GPU, since the driver compiles the SPIR-V at
the first launch. The driver chooses the size of a kernel's sub-groups. A GPU without `double`
refuses a module that uses it, and the log carries the driver's words.

A device tells its architecture by the version of its graphics, its UUID, its PCI address and model
number, and how many slices, subslices, execution units and threads it has. Free memory needs the
management interface of Level Zero, which the backend does not open, so the device has no
`aspect::ext_intel_free_memory`.

## How it fits the shared code

How streams, markers, memory, launches and graphs behave is in
`modules/backend/gpu_driver/README.md`. `source/` has one class per interface of the driver, and
`open_level_zero_driver()` puts them together. Level Zero differs from CUDA in five places:

- **A stream** is an immediate command list that runs in order (`CommandStream`).
- **An event** is signalled once. The event of a marker therefore takes a new one from the
  `EventPool` at each record. A reset under a waiting stream would stop the stream for good, so an
  event is used again only when it is signalled and every stream that waited for it has passed: each
  such stream names the next event it signals, and that one must be reached too.
- **A timed marker** writes the device's clock to host memory. The clock starts again after its last
  bit, so times are compared as differences shorter than half a round (`DeviceClock`).
- **A kernel** keeps the arguments of its next launch, so launches of one kernel take turns
  (`LevelZeroKernel`). A kernel with dynamic local memory has a second argument, which holds its
  size.
- **A graph** is a command list made to run in order and closed. A launch appends it to the
  stream's list through `zeCommandListImmediateAppendCommandListsExp`; a driver without
  `ZE_experimental_immediate_command_list_append` has no graphs, and the runtime gives it the nodes
  one by one. A list must not run twice at once, so a graph keeps up to four equal lists in turn. An
  update needs a new graph.

The devices of one driver share a context, so a stream on one waits for a marker of another. A
marker of another driver is waited for on the host.

The module depends on `backend_interface`, `device_image`, `dynamic_library`, `gpu_driver` and
`status`, and its sources on `external_resources`, `graph`, `kernel_slots`, `logging`,
`target_contract`, `target_spirv` and `version`.

The tests are in `tests/backend/level_zero/`.
