# tests/compiler/spirv_target

- `test_spirv_target.cpp`: the name the target answers to.
- `test_spirv_compiler.cpp`: the line of `llvm-spirv` and the search for kernels in a module the
  test writes word by word. A kernel that calls the functions named for sizes, also through another
  function, gets the execution modes and loses the calls. The runner starts nothing and the files
  are in memory.
