# recording_backend

An internal module: a context that runs nothing. It writes down what it is given and answers as a
test says. The tests of the runtime's modules share it; no library and no program links it.

| Header | Holds |
| --- | --- |
| `recording.hpp` | `Recording`, the answers a test chooses and what the context was asked |
| `recording_context.hpp` | `RecordingContext`, which creates the streams and markers of one recording |
| `recording_stream.hpp` | `RecordingStream`, which writes each command down as a line such as `copy 16` |
| `recording_marker.hpp` | `RecordingMarker`, which is reached when the recording says so; its number is its time |
| `recording_memory.hpp` | `RecordingMemory`, which counts its allocations and runs out at a chosen one |
| `recording_module_cache.hpp` | `RecordingModuleCache`, which knows the kernels a test puts into the recording and describes them alike |

A new recording agrees to everything, and its markers are not reached. A test changes the fields it
needs:

```cpp
context.recording().end = Status::OutOfDeviceMemory;
```

Source: `tests/runtime/submission/test_mark.cpp`

`context.offer<T>(feature)` gives the context a capability, and `context.load_with(loader)` another
source of kernels.

Any thread may use the context, and a stream belongs to one thread at a time, as `backend_interface`
says. A test reads the recording and changes its answers while no other thread gives commands. The
lines of two streams come in the order in which their threads got there.

The module depends on `backend_interface` and `status`.

The tests are in `tests/runtime/recording_backend/`.
