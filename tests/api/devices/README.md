# tests/api/devices

- `test_device.cpp`, `test_device_selector.cpp`: how a program finds a device, and that none is
  split.
- `test_device_queries.cpp`, `test_memory_queries.cpp`, `test_vector_queries.cpp`,
  `test_float_queries.cpp`: the answers of the host device.
- `test_image_queries.cpp`, `test_partition_queries.cpp`: what a device without images and without
  parts answers.
- `test_device_question.cpp`: a question nobody answers throws.
- `test_platform.cpp`, `test_context.cpp`: the devices of a platform and of a context.
- `test_context_access.cpp`: what the queues read from a context.
- `test_device_access.cpp`: the exported functions, with short rooms and unknown questions.
- `test_text_reading.cpp`: a text of 128 characters takes one call, a longer one two.
- `compile_aspect.cpp`, `compile_backend.cpp`, `compile_device_type.cpp`: the enumerations match the
  questions, the number of the host backend and the kinds of processor.

`host_device.hpp` finds the device of the host backend, which the medium tests load.
