# tests/compiler/nvptx_target

- `test_nvptx_target.cpp`: the architectures the target answers to, generic or not.
- `test_nvptx_compiler/test_tool_lines.cpp`: the options of the front end's pass, the search for
  kernels in PTX as LLVM writes it, the directive for a fixed group size and the line of `ptxas`.
  The runner starts nothing and the files are in memory.
- `test_nvptx_compiler/test_generated_code.cpp`: the PTX a real front end writes under those
  options. No kernel holds private memory, a loop ends with a branch to its start, and a division
  rounds as IEEE asks and keeps denormals.
  It needs neither a GPU nor NVIDIA's tools.
