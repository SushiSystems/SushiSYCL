# tests/compiler/spirv_target

- `test_spirv_target.cpp`: the name the target answers to.
- `test_spirv_compiler/test_tool_lines.cpp`: the line of `llvm-spirv` and the search for kernels in
  a module the test writes word by word. A kernel that calls the functions named for sizes, also
  through another function, gets the execution modes and loses the calls. The runner starts nothing
  and the files are in memory.
- `test_spirv_compiler/test_generated_code.cpp`: the LLVM code a real front end writes under the
  options; a long member function stands in the kernel and not behind a call.
