# tests/extension/intel_descriptors

- `test_identity_descriptors.cpp`, `test_memory_descriptors.cpp`, `compile_unit_descriptors.cpp`:
  each descriptor asks by the name of its key in `runtime/intel_device_info`, and the host, which
  has none of the aspects, refuses with `errc::feature_not_supported`.
- `test_optional_answer.cpp`: the refusal names the question.
- `compile_intel_descriptors.cpp`: the version of the extension.

`missing_answer.hpp` asks the host and returns its refusal. The answers of the GPUs are checked
beside their backends.
