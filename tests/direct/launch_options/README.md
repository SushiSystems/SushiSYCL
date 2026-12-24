# tests/direct/launch_options

- `compile_cooperative.cpp`: the option asks that the groups run at once.
- `compile_dynamic_local.cpp`: the option is one a launch takes, and it asks for the bytes of its
  elements.
- `test_kernel_scratch.cpp`: a kernel finds its borrowed memory in its own object, in both language
  modes.
