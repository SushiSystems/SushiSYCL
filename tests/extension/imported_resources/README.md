# tests/extension/imported_resources

- `compile_external_mem_handle_type.cpp`, `compile_external_semaphore_handle_type.cpp`: the numbers
  of the kinds, and which semaphores count.
- `compile_resource_handles.cpp`, `compile_external_mem_descriptor.cpp`,
  `compile_external_semaphore_descriptor.cpp`, `compile_external_mem.cpp`,
  `compile_external_semaphore.cpp`: descriptions and names are plain data.
- `compile_resource_macros.cpp`: the two macros a program asks.
- `test_resource_request.cpp`: a handle type that does not fit its resource is refused.
- `test_resource_access.cpp`: the exported functions over a fake device: an import, a mapping and
  their end, a kind the device does not list, and a device without the capability.
- `test_resource_device.cpp`: the device is one of the context's.
- `test_external_memory_functions.cpp`, `test_external_semaphore_functions.cpp`: what a program gets
  on the host, which imports nothing.
- `test_semaphore_members.cpp`: the values of semaphores, out-of-order queues, and the members of
  `sycl::queue` and `sycl::handler` down to the device.

No test here holds memory or a semaphore of Vulkan. The calls to the drivers are tested in
`tests/backend/gpu_driver/test_gpu_device/` over a recorded driver.
