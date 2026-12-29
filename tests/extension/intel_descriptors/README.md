# tests/extension/intel_descriptors

- `test_identity_descriptors.cpp`, `test_memory_descriptors.cpp`, `compile_unit_descriptors.cpp`:
  each descriptor asks by the name of its key in `runtime/intel_device_info`, and the host, which
  has none of the aspects, refuses with `errc::feature_not_supported`. The GPU of the machine
  writes its PCI address as the system does and counts no more free memory than it has; a machine
  without one skips those two tests.
- `test_optional_answer.cpp`: the refusal names the question.
- `compile_intel_descriptors.cpp`: the version of the extension.

`missing_answer.hpp` asks the host and returns its refusal, and `gpu_device_test.hpp` holds the
fixture that skips a test without a GPU. The call each backend makes to its
driver is checked beside the backend. `tests/umbrella/spec_headers` checks that Vulkan finds the
same GPU by its `uuid`.
