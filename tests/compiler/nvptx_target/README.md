# tests/compiler/nvptx_target

- `test_nvptx_target.cpp`: the architectures the target answers to, generic or not.
- `test_nvptx_compiler.cpp`: the options of the front end's pass, the search for kernels in PTX as
  LLVM writes it, the directive for a fixed group size and the line of `ptxas`. The runner starts
  nothing and the files are in memory.
