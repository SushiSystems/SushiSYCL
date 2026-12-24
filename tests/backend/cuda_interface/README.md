# tests/backend/cuda_interface

The tests run on a vendor of their own, so what they promise holds for `cuda` and for `hip`.

- `test_open_device.cpp`: a call is made in the context of its device or not at all.
- `test_shared_parts.cpp`: which parts of a driver a device gets.
- `test_device_listing.cpp`, `test_device_traits.cpp`: how many devices are listed, and what is read
  about one.
- `test_driver_streams.cpp`: the order of a launch's dimensions, how a launch hands its kernel object
  over, and how a set counts.
- `test_driver_events.cpp`: when an event is reached, what it tells about a failed kernel, and when
  it takes the time.
- `test_driver_memory.cpp`, `test_driver_ordered_memory.cpp`: each kind of memory is freed by its own
  call, and a failure names the kind that ran out.
- `test_driver_cooperation.cpp`: how many groups run at once, and how such a launch gives its
  argument.
- `test_driver_external_memory.cpp`, `test_driver_external_semaphores.cpp`, `test_driver_peers.cpp`:
  memory and semaphores of Vulkan, and the memory of another device.
- `test_driver_graphs.cpp`: a launch in a graph, its change in place, copies of rows that need a new
  graph, and what is destroyed.
- `test_driver_modules.cpp`: what a driver tells about a kernel.
- `test_driver_errors.cpp`: the log line of a failed call.
- `test_external_descriptions.cpp`: how handles of both systems are described to a driver.
- `test_driver_address.cpp`, `test_graph_nodes.cpp`, `test_launch_argument.cpp`: what the calls are
  filled in with.
- `compile_driver_functions.cpp`, `compile_driver_status.cpp`, `compile_vendor.cpp`: a table without
  functions, what error numbers mean, and what counts as a vendor.

`fake_vendor.hpp` holds that vendor. `tests/backend/fake_driver.hpp` holds the functions it records
its calls with; the drivers of `tests/backend/cuda/` and `tests/backend/hip/` are made of the same.
