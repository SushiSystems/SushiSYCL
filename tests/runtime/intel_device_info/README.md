# tests/runtime/intel_device_info

- `compile_intel_device_queries.cpp`, `compile_intel_aspects.cpp`: no two questions and no two
  aspects share a name.

`tests/extension/intel_descriptors/` checks that the descriptors ask by these names, and the tests
of each backend check its answers.
