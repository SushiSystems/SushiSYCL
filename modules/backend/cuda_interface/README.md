# cuda_interface

An internal module: the calls the drivers of NVIDIA and AMD both have. HIP copies the CUDA driver
function by function, so the backends `cuda` and `hip` share one implementation of most interfaces
of `modules/backend/gpu_driver/`. A backend names its differences in one type, its vendor.

| Header | Holds |
| --- | --- |
| `vendor.hpp` | `Vendor`, what the type of a vendor must name: its functions, its attributes, its context, its name and two numbers |
| `driver_functions.hpp` | `DriverFunctions`, the functions whose parameters differ in a type at most; the function table of each backend derives from it |
| `open_device.hpp` | `OpenDevice`, the context of a device, through which every call goes |
| `driver_streams.hpp`, `driver_modules.hpp`, `driver_graphs.hpp` | The shared calls of three interfaces, from which each vendor derives the rest |
| `driver_events.hpp`, `driver_memory.hpp`, `driver_ordered_memory.hpp`, `driver_cooperation.hpp`, `driver_external_memory.hpp`, `driver_external_semaphores.hpp`, `driver_peers.hpp` | One class per interface, complete for both vendors |
| `shared_parts.hpp` | `shared_parts()`, which puts those complete classes into a `GpuDriver`, as far as the device can do what they offer |
| `device_listing.hpp` | `count_devices()` and `list_device()`, by which a backend lists its GPUs |
| `device_traits.hpp` | `read_traits()`, what both drivers tell about a device |
| `driver_errors.hpp`, `driver_status.hpp` | How a failed call is logged, and what the error numbers mean |
| `external_descriptions.hpp` | The structures by which both drivers take memory and semaphores of Vulkan |
| `graph_nodes.hpp`, `launch_argument.hpp`, `driver_address.hpp` | What the calls above are filled in with |

## Calling a driver

A function of a table is a `NamedFunction` (`modules/foundation/dynamic_library/`). `OpenDevice`
makes the context current when another one is, calls the function and hands its error to
`checked()`. That logs one `ERROR` line with the name of the function and the driver's own words,
and returns the status. A kernel the system stopped because it ran too long is told by its
cause instead: the line names the time limit of a GPU with a display, `TdrDelay` on Windows.

## Adding a vendor

A vendor writes its function table, its context and its attributes. It derives streams, modules and
graphs from the shared classes and adds the calls whose parameters are its own: copies of rows, the
load of a module, and the nodes for copies and sets. `cuda_driver.cpp` and `hip_driver.cpp` show the
whole assembly.

The module depends on `backend_interface`, `dynamic_library`, `external_resources`, `gpu_driver`,
`intel_device_info` and `status`, and its sources on `logging`.

The tests are in `tests/backend/cuda_interface/`, over a vendor that records its calls.
