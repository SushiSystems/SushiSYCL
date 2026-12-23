# tests/runtime/recording_backend

- `test_recording_context.cpp`: streams and markers share the recording, refusals, offered
  capabilities, and commands from several threads.
- `test_recording_stream.cpp`: the lines a stream writes down and the answers it gives.
- `test_recording_marker.cpp`: what a marker answers.
- `test_recording_memory.cpp`: pointer queries, alignment, running out and freeing twice.
- `test_recording_module_cache.cpp`: which kernels it finds, and the lines it writes down.
- `compile_recording.cpp`: a recording is an aggregate a test can fill.
