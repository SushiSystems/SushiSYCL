# tests/backend/gpu_driver

No test here needs a GPU: `RecordingDriver` writes the calls down, and a test reads them.

- `test_gpu_device/test_streams.cpp`: which calls a launch, a copy, a strided copy and a set make,
  and which launches are refused.
- `test_gpu_device/test_cooperation.cpp`: groups that wait for each other are launched in one call
  of their own, and the driver is asked how many of their size run at once.
- `test_gpu_device/test_answers.cpp`: a live answer is asked for each time, a fact is not.
- `test_gpu_device/test_markers.cpp`: a marker is its event, and a timed one is put on the host's
  clock.
- `test_gpu_device/test_memory.cpp`: alignment, pointer queries, refusals and ordered memory.
- `test_gpu_device/test_kernels.cpp`: an image is loaded once, the next code is tried when the
  device refuses one, and an unregistered image is unloaded.
- `test_gpu_traits.cpp`: the answers that follow from a driver's words.
- `compile_driver_status.cpp`: what the errors of a driver mean.
- `compile_driver_handles.cpp`: one kind of handle does not become another.
- `compile_gpu_driver.cpp`, `compile_stream_calls.cpp`, `compile_cooperative_calls.cpp`,
  `compile_event_calls.cpp`, `compile_memory_calls.cpp`, `compile_module_calls.cpp`: the interfaces
  can be deleted through their base.

| Helper | Holds |
| --- | --- |
| `recording_driver.hpp` | The driver that records, and a context over it |
| `recorded_image.hpp` | An image whose code is text |
