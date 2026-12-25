# tests/backend/gpu_driver

No test here needs a GPU: the parts of `recording_driver()` write the calls down, and a test reads
them.

- `test_gpu_device/test_streams.cpp`: which calls a launch, a copy, a strided copy and a set make,
  and which launches are refused.
- `test_gpu_device/test_cooperation.cpp`: groups that wait for each other are launched in one call
  of their own, and the driver is asked how many of their size run at once.
- `test_gpu_device/test_answers.cpp`: a live answer is asked for each time, a fact is not.
- `test_gpu_device/test_markers.cpp`: a marker is its event, and a timed one is put on the host's
  clock.
- `test_gpu_device/test_memory.cpp`: alignment, pointer queries, refusals and ordered memory.
- `test_gpu_device/test_external_memory.cpp`: mapped memory of another interface is USM of the
  device until it is unmapped, and `free` refuses it.
- `test_gpu_device/test_external_semaphores.cpp`: a wait and a signal go to the stream of the
  command with their value.
- `test_gpu_device/test_peers.cpp`: the memory of another device is opened and closed once.
- `test_gpu_device/test_graphs.cpp`: a graph reaches the driver once and is launched with one call,
  a command the driver splits becomes a chain of nodes, and new commands replace old ones in place.
- `test_gpu_device/test_foreign_objects.cpp`: a stream, a marker or a context of another backend
  is refused, and the driver never sees it.
- `test_node_graph_calls.cpp`: nodes are added behind the ones they wait for, a failure destroys the
  graph, and an update that cannot happen in place changes nothing.
- `test_driver_graph.cpp`: a node names the nodes it waits for.
- `test_gpu_device/test_kernels.cpp`: an image is loaded once, the next code is tried when the
  device refuses one, and an unregistered image is unloaded.
- `test_gpu_traits.cpp`: the answers that follow from a driver's words.
- `test_platform_handles/`: the kinds of handles to memory and semaphores, one source for Linux and
  one for Windows, each compiled to nothing on the other.
- `compile_driver_handles.cpp`: one kind of handle does not become another.
- `compile_gpu_driver.cpp`: a driver has one owner, who can hand it on.
- `compile_command_calls.cpp`, `compile_stream_calls.cpp`, `compile_cooperative_calls.cpp`,
  `compile_event_calls.cpp`, `compile_memory_calls.cpp`, `compile_ordered_memory_calls.cpp`,
  `compile_module_calls.cpp`, `compile_external_semaphore_calls.cpp`, `compile_peer_calls.cpp`,
  `compile_graph_calls.cpp`: the interfaces can be deleted through their base.

| Helper | Holds |
| --- | --- |
| `driver_record.hpp` | What the driver was asked, and what it answers |
| `recording_driver.hpp` | The driver that records, put together from its parts, and a context over it |
| `recording_streams.hpp`, `recording_events.hpp`, `recording_memory.hpp`, `recording_modules.hpp` | The parts every driver has |
| `recording_ordered_memory.hpp`, `recording_cooperation.hpp`, `recording_external_memory.hpp`, `recording_external_semaphores.hpp`, `recording_peers.hpp`, `recording_graphs.hpp` | The parts only some devices have |
| `recorded_image.hpp` | An image whose code is text |
