# tests/compiler/nvptx_target

- `test_nvptx_target.cpp`: the architectures the target answers to, generic or not.
- `test_nvptx_compiler/test_tool_lines.cpp`: the options of the front end's two runs, the search for
  kernels in PTX as LLVM writes it, the directive for a fixed group size and the line of `ptxas`.
- `test_nvptx_compiler/test_loop_ends.cpp`: the last comparison of a loop as LLVM writes it and as
  `ptxas` gets it. Like the file above it starts no program and holds its files in memory.
- `test_nvptx_compiler/test_generated_code.cpp`: the PTX a real front end writes in its two runs. No
  kernel holds private memory, a loop ends with a branch to its start, an unrolled one counts its
  turns down to zero and keeps one address for each array, and a division rounds as IEEE asks and
  keeps denormals.
  It needs neither a GPU nor NVIDIA's tools.
