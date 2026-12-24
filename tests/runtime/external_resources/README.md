# tests/runtime/external_resources

- `compile_external_resource.cpp`: a resource names nothing until it is told.
- `compile_external_memory_kind.cpp`, `compile_external_semaphore_kind.cpp`: the numbers are those
  of the SYCL extension, and a timeline or a fence counts.
- `compile_external_resource_queries.cpp`: no two questions share a name.
- `compile_external_memory.cpp`, `compile_external_semaphore.cpp`: each capability is an interface
  with a name.
- `test_semaphore_commands.cpp`: a command calls the capability with its stream, semaphore and
  value, and is given after a failure too.

`tests/backend/gpu_driver/` runs both capabilities over a recorded driver.
