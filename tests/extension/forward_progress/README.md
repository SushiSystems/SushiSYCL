# tests/extension/forward_progress

- `compile_forward_progress_guarantee.cpp`, `compile_execution_scope.cpp`,
  `compile_forward_progress.cpp`: the numbers of the enumerators and the version of the extension.
- `compile_progress_rules.cpp`: a promise relative to a broader scope counts for every scope on the
  way.
- `test_progress_descriptors.cpp`: the CPU keeps started groups running and promises its sub-groups
  and work-items nothing, and each question goes to the key of `runtime/group_progress`.
- `test_progress_properties.cpp`: a kernel that asks for more than the device promises is refused
  with `errc::feature_not_supported`.
- `test_kernel_queue_queries.cpp`: the host runs one group per thread at once, and none of a size it
  does not take.
- `test_use_root_sync.cpp`: on the host and on the GPUs of `SY_GPU_TARGETS`, as many groups as the
  device runs at once end although each waits for the one behind it, and one group more is refused
  with `errc::nd_range`.
